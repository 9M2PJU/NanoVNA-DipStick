/*
 * DipStick for the original NanoVNA-F: signal source, codec and sampling.
 * GPL v3 or later, like DipStick.
 *
 * NEVER RUN ON A REAL UNIT YET. How the board measures, from the maker's public source
 * (github.com/flyoob/NanoVNA-F, GPL v3, by BH5HNU, built on edy555's NanoVNA):
 *   An Si5351 (26 MHz crystal) makes the test signal on CLK1 and the same signal plus 5 kHz on
 *   CLK0. Above 270 MHz both run on harmonics. Two mixers bring the reference and the reflected
 *   signal down to 5 kHz, and a TLV320AIC3204 audio codec samples the pair at 48 kHz: left is the
 *   reference, right is the reflection (its IN3 input).
 *   The processor is the I2S master and also gives the codec its clock: 73.728 MHz / 6 = 12.288 MHz
 *   on PC6, which is 256 x 48 kHz. That is why this board has a 12.288 MHz crystal.
 *
 *   Chip bus (I2C)    SCL PB8, SDA PB9: Si5351 at 0x60, codec at 0x18
 *   Codec reset       PB11 (low = reset)
 *   I2S2              WS PB12, CK PB13, data in PB15, master clock PC6; samples arrive by DMA1 channel 4
 *
 * The Si5351 tuning plan and the codec set-up are the maker's own files (si5351_f.c, aic3204_f.c).
 * One reading is the maker's method too: the two channels are multiplied by a 5 kHz sine and
 * cosine over whole milliseconds, and the reflection is divided by the reference.
 */
#include <math.h>
#include "f_shim.h"
#include "si5351_f.h"
#include "rf.h"

#define RCC_AHBENR   REG(0x40021014)
#define RCC_APB1ENR  REG(0x4002101C)
#define SPI2_CR2     REG(0x40003804)
#define SPI2_SR      REG(0x40003808)
#define SPI2_DR_ADDR 0x4000380C
#define SPI2_I2SCFGR REG(0x4000381C)
#define SPI2_I2SPR   REG(0x40003820)
#define DMA_CCR4     REG(0x40020044)
#define DMA_CNDTR4   REG(0x40020048)
#define DMA_CPAR4    REG(0x4002004C)
#define DMA_CMAR4    REG(0x40020050)

#define IF_HZ   5000
#define FS      48000u
#define BLOCK   48u               /* one millisecond: five whole cycles of 5 kHz */
#define SETTLE  144u              /* 3 ms thrown away after a change, as the maker's sweep does */

/* ---------------- chip bus, by hand: about 100 kHz ---------------- */
#define SCL 8
#define SDA 9
#define I2C_T 60
static void i2c_start(void) { PIN_HI(GPIOB, SDA); PIN_HI(GPIOB, SCL); spin(I2C_T); PIN_LO(GPIOB, SDA); spin(I2C_T); PIN_LO(GPIOB, SCL); spin(I2C_T); }
static void i2c_stop(void)  { PIN_LO(GPIOB, SDA); spin(I2C_T); PIN_HI(GPIOB, SCL); spin(I2C_T); PIN_HI(GPIOB, SDA); spin(I2C_T); }
static int i2c_tx(uint8_t b) {
  for (int i = 0; i < 8; i++, b <<= 1) {
    PIN_SET(GPIOB, SDA, b & 0x80);
    spin(I2C_T); PIN_HI(GPIOB, SCL); spin(I2C_T); PIN_LO(GPIOB, SCL);
  }
  PIN_HI(GPIOB, SDA); spin(I2C_T); PIN_HI(GPIOB, SCL); spin(I2C_T);
  int ack = !((G_IDR(GPIOB) >> SDA) & 1);
  PIN_LO(GPIOB, SCL); spin(I2C_T);
  return ack;
}
/* The two calls the maker's drivers use. 0 = sent and acknowledged. */
int i2c_write_regs(uint8_t addr, uint8_t reg, uint8_t *dat, uint8_t cnt) {
  i2c_start();
  int ok = i2c_tx((uint8_t)(addr << 1)) && i2c_tx(reg);
  for (int i = 0; ok && i < cnt; i++) ok = i2c_tx(dat[i]);
  i2c_stop();
  return ok ? 0 : -1;
}
int i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t dat) { return i2c_write_regs(addr, reg, &dat, 1); }
static int i2c_present(uint8_t addr) {
  i2c_start();
  int ack = i2c_tx((uint8_t)(addr << 1));
  i2c_stop();
  return ack;
}

/* ---------------- samples from the codec: I2S2 as master, receiving, into a ring by DMA ---------------- */
#define NFR 960u                               /* frames in the ring: 20 ms */
static uint16_t ring[NFR * 2];                 /* left (reference), right (reflection), ... */
static uint32_t rd;                            /* next frame to read */
static int dead;                               /* the codec stopped delivering */

static uint32_t i2s_wr(void) { uint32_t n = DMA_CNDTR4; return (n && n <= NFR * 2) ? (NFR * 2 - n) / 2 : 0; }
static uint32_t i2s_avail(void) { return (i2s_wr() + NFR - rd) % NFR; }
static int i2s_wait(uint32_t n) {
  uint32_t t0 = now_ms();
  while (i2s_avail() < n) {
    if (now_ms() - t0 > 60) { dead = 1; return 0; }
  }
  return 1;
}
static void i2s_skip(uint32_t n) {
  while (n && !dead) {
    uint32_t k = n > NFR / 2 ? NFR / 2 : n;
    if (!i2s_wait(k)) return;
    rd = (rd + k) % NFR;
    n -= k;
  }
}

/* sin and cos of 5 kHz at 48 kHz, 48 steps of 37.5 degrees starting at 18.75 (the maker's table) */
static const int16_t sincos_tbl[48][2] = {
  { 10533,  31029 }, { 27246,  18205 }, { 32698,  -2143 }, { 24636, -21605 },
  {  6393, -32138 }, {-14493, -29389 }, {-29389, -14493 }, {-32138,   6393 },
  {-21605,  24636 }, { -2143,  32698 }, { 18205,  27246 }, { 31029,  10533 },
  { 31029, -10533 }, { 18205, -27246 }, { -2143, -32698 }, {-21605, -24636 },
  {-32138,  -6393 }, {-29389,  14493 }, {-14493,  29389 }, {  6393,  32138 },
  { 24636,  21605 }, { 32698,   2143 }, { 27246, -18205 }, { 10533, -31029 },
  {-10533, -31029 }, {-27246, -18205 }, {-32698,   2143 }, {-24636,  21605 },
  { -6393,  32138 }, { 14493,  29389 }, { 29389,  14493 }, { 32138,  -6393 },
  { 21605, -24636 }, {  2143, -32698 }, {-18205, -27246 }, {-31029, -10533 },
  {-31029,  10533 }, {-18205,  27246 }, {  2143,  32698 }, { 21605,  24636 },
  { 32138,   6393 }, { 29389, -14493 }, { 14493, -29389 }, { -6393, -32138 },
  {-24636, -21605 }, {-32698,  -2143 }, {-27246,  18205 }, {-10533,  31029 }
};

/* Add up n frames (a multiple of 48) of both channels against the table. re = cos sum, im = sin sum. */
static void i2s_acc(uint32_t n, cf_t *ref, cf_t *dut, int *lo, int *hi) {
  int64_t rs = 0, rc = 0, ss = 0, sc = 0;
  int mn = 32767, mx = -32768;
  uint32_t ph = 0;
  if (i2s_avail() > 2 * BLOCK) rd = i2s_wr();   /* nothing was read for a while: start from now, not from stale frames */
  while (n && !dead) {
    uint32_t k = n > BLOCK ? BLOCK : n;
    if (!i2s_wait(k)) break;
    for (uint32_t i = 0; i < k; i++) {
      int r = (int16_t)ring[rd * 2], x = (int16_t)ring[rd * 2 + 1];
      int s = sincos_tbl[ph][0], c = sincos_tbl[ph][1];
      rs += r * s; rc += r * c;
      ss += x * s; sc += x * c;
      if (r < mn) mn = r;
      if (r > mx) mx = r;
      rd = (rd + 1) % NFR;
      if (++ph == 48) ph = 0;
    }
    n -= k;
  }
  ref->re = (float)rc; ref->im = (float)rs;
  dut->re = (float)sc; dut->im = (float)ss;
  if (lo) *lo = mn;
  if (hi) *hi = mx;
}

static int i2s_start(void) {
  RCC_AHBENR |= 1;                              /* DMA1 */
  RCC_APB1ENR |= 1u << 14;                      /* SPI2 */
  pin_mode(GPIOB, 12, PM_AF50);                 /* WS */
  pin_mode(GPIOB, 13, PM_AF50);                 /* CK */
  pin_mode(GPIOB, 15, PM_IN);                   /* data from the codec */
  pin_mode(GPIOC, 6, PM_AF50);                  /* master clock to the codec */
  SPI2_I2SCFGR = 0;
  DMA_CCR4 = 0;
  SPI2_I2SPR = (1u << 9) | 3;                   /* master clock out; 73.728 MHz / (256 x 6) = 48 kHz */
  SPI2_I2SCFGR = (1u << 11) | (3u << 8);        /* I2S mode, master receive, Philips standard, 16 bits in 16 */
  DMA_CPAR4 = SPI2_DR_ADDR;
  DMA_CMAR4 = (uint32_t)ring;
  DMA_CNDTR4 = NFR * 2;
  DMA_CCR4 = (2u << 12) | (1u << 10) | (1u << 8) | (1u << 7) | (1u << 5);   /* 16 bit, step memory, circular */
  DMA_CCR4 |= 1;
  SPI2_CR2 |= 1;                                /* DMA on receive */
  SPI2_I2SCFGR |= 1u << 10;                     /* go */
  delay_ms(20);
  uint32_t a = i2s_wr();
  delay_ms(5);
  return i2s_wr() != a;                         /* the ring is filling */
}

/* ---------------- the board ---------------- */
static uint32_t cur_freq;
static int8_t gain_band = -1;

int rf_init(void) {
  int flags = 0;
  PIN_HI(GPIOB, SCL); PIN_HI(GPIOB, SDA);
  pin_mode(GPIOB, SCL, 0x6); pin_mode(GPIOB, SDA, 0x6);     /* open drain */
  delay_ms(2);
  i2c_stop();
  if (i2c_present(0x60)) flags |= RF_SI5351_FOUND;
  /* the maker's start-up order: signal source, codec reset, codec, then the samples */
  si5351_init();
  PIN_LO(GPIOB, 11); pin_mode(GPIOB, 11, PM_OUT2); delay_ms(5);
  PIN_HI(GPIOB, 11); delay_ms(5);
  SPI2_I2SCFGR = 0;
  tlv320aic3204_init_slave();
  tlv320aic3204_select_in3();                   /* right channel = reflection */
  if (i2s_start()) flags |= RF_ADC_RUNNING;
  rd = i2s_wr();
  cur_freq = 0; gain_band = -1;
  return flags;
}

/* 50 kHz to 1.35 GHz. The maker's gain steps: more gain as the harmonics get weaker. */
void rf_set_freq(uint32_t f) {
  if (f < 50000u) f = 50000u;
  if (f > 1350000000u) f = 1350000000u;
  if (f == cur_freq) return;
  int band = f > BASE_MAX * 3u ? 3 : f > BASE_MAX * 2u ? 2 : f > BASE_MAX ? 1 : 0;
  si5351_set_frequency_with_offset_expand((int)f, IF_HZ,
      f <= BASE_MAX ? SI5351_CLK_DRIVE_STRENGTH_2MA : SI5351_CLK_DRIVE_STRENGTH_8MA);
  if (band != gain_band) {
    static const uint8_t lg[4] = {0, 40, 48, 68}, rg[4] = {10, 47, 55, 75};
    tlv320aic3204_set_gain(lg[band], rg[band]);         /* waits 40 ms itself when the gain changes */
    gain_band = (int8_t)band;
  }
  cur_freq = f;
  rd = i2s_wr();                                /* start counting the settling time from here */
  dead = 0;
  i2s_skip(SETTLE);
}

/* Both channels are sampled together, so one pass gives the reference and the test port. */
void rf_measure(rf_meas_t *m, uint32_t n) {
  dead = 0;
  i2s_acc(n, &m->ref, &m->dut, &m->lo, &m->hi);
  m->aux = m->ref;
  m->ok = !dead;
}

int rf_measure_s11(cf_t *g, uint32_t n) {
  cf_t ref, dut;
  dead = 0;
  i2s_acc(n, &ref, &dut, 0, 0);
  float d = ref.re * ref.re + ref.im * ref.im;
  if (dead || d <= 0) { g->re = g->im = 0; return 0; }
  g->re = (dut.re * ref.re + dut.im * ref.im) / d;       /* the maker's formula: reflection / reference */
  g->im = (dut.im * ref.re - dut.re * ref.im) / d;
  return 1;
}

float rf_level_db(const cf_t *z, uint32_t n) {
  float mag = sqrtf(z->re * z->re + z->im * z->im);
  float pk = 2.0f * mag / ((float)n * 32767.0f);         /* peak, in codec counts */
  if (pk < 0.01f) pk = 0.01f;
  return 20.0f * log10f(pk / 32768.0f);
}
