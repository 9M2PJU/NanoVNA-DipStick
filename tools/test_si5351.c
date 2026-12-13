/*
 * Host unit test for si5351.c: changing the Generator chip setting (band mode)
 * must not leave the codec gain, the PLLs or the output dividers of the old
 * table in place.
 *
 * si5351_set_frequency() only rewrites what it thinks has changed, judged from
 * band_s[current_band]. When the band table is swapped, that entry belongs to
 * the new table, not to what is in the hardware. Measured on an H4 (4.4_ZK):
 * a sweep near 870 MHz under MS5351 (codec gain 30), then SWC5351 (gain 0 in
 * every entry the H4 uses) left gain 30 in place until power-off, so HF read an
 * OPEN as 0.985 instead of 0.672. A calibration taken then is wrong afterwards.
 *
 * The real si5351.c runs against a fake I2C register file and a fake codec. For
 * every pair of settings and a grid of frequencies before and after the change,
 * the codec gain and the three output frequencies (decoded from the PLL and
 * multisynth registers) must be what the new setting gives without the change.
 * Drive strength is not compared: in normal use it also depends on the sweep's
 * history (it is only rewritten with the divider).
 */
#include <stdio.h>
#include <string.h>
#include "ch.h"
#include "nanovna.h"

config_t config;

static uint8_t reg[256];                      // the generator's registers, as written
static int codec_l = -1, codec_r = -1;        // the codec's MICPGA gains, as written

bool i2c_transfer(uint8_t addr, const uint8_t *w, size_t wn) {
  (void)addr;
  for (size_t i = 1; i < wn; i++) reg[(uint8_t)(w[0] + i - 1)] = w[i];
  return true;
}
bool i2c_receive(uint8_t addr, const uint8_t *w, size_t wn, uint8_t *r, size_t rn) {
  (void)addr; (void)wn;
  for (size_t i = 0; i < rn; i++) r[i] = reg[(uint8_t)(w[0] + i)];
  return true;
}
void tlv320aic3204_set_gain(uint8_t lgain, uint8_t rgain) { codec_l = lgain; codec_r = rgain; }
void generate_DSP_Table(int offset) { (void)offset; }
#define chThdSleepMicroseconds(us) ((void)(us))
#define US2ST(us) (us)

#include "../si5351.c"

static const char *mode_name[] = {"Si5351", "MS5351", "SWC5351"};
static const uint32_t freqs[] = {1500000U, 14000000U, 50000000U, 146000000U, 222000000U,
                                 295000000U, 305000000U, 435000000U, 600000000U, 868000000U, 915000000U, 1000000000U};
#define NF (int)(sizeof freqs / sizeof freqs[0])
#define AUTO_POWER 255                         // DipStick sweeps at power 255 (auto: the table's drive)

static void boot(int mode) {
  memset(reg, 0, sizeof reg); codec_l = codec_r = -1;
  memset(&config, 0, sizeof config);
  config._harmonic_freq_threshold = FREQUENCY_THRESHOLD;
  config._IF_freq = FREQUENCY_OFFSET;
  config._xtal_freq = XTALFREQ;
  config._band_mode = mode;
  current_band = 0; current_power = 0; current_freq = 0;
  memset(clk_cache, 0, sizeof clk_cache);
  si5351_init();
}

// (512 + P1 + P2/P3) / 128 from a PLL (26, 34) or multisynth (42, 50, 58) register block
static double ratio(const uint8_t *r, int b) {
  uint32_t p3 = ((uint32_t)(r[b + 5] >> 4) << 16) | (r[b] << 8) | r[b + 1];
  uint32_t p1 = ((uint32_t)(r[b + 2] & 3) << 16) | (r[b + 3] << 8) | r[b + 4];
  uint32_t p2 = ((uint32_t)(r[b + 5] & 15) << 16) | (r[b + 6] << 8) | r[b + 7];
  return (512.0 + p1 + (p3 ? (double)p2 / p3 : 0.0)) / 128.0;
}
// Output frequency of CLKn as the registers set it
static double clk_hz(const uint8_t *r, int n) {
  double pll = XTALFREQ * ratio(r, (r[16 + n] & SI5351_CLK_PLL_SELECT_B) ? 34 : 26);
  int b = 42 + 8 * n;
  return pll / ratio(r, b) / (1 << ((r[b + 2] >> 4) & 7));
}
static int same_freqs(const uint8_t *a, const uint8_t *b) {
  for (int n = 0; n < 3; n++) {
    double fa = clk_hz(a, n), fb = clk_hz(b, n);
    if (fa < fb * (1 - 1e-9) || fa > fb * (1 + 1e-9)) return 0;
  }
  return 1;
}

int main(void) {
  int fails = 0, cases = 0;
  printf("Unit test: si5351 band mode change (codec gain, output frequencies)\n");
  for (int from = 0; from < 3; from++)
    for (int to = 0; to < 3; to++) {
      if (from == to) continue;
      for (int i = 0; i < NF; i++)
        for (int j = 0; j < NF; j++) {
          // What a unit that booted with the new setting does: sweep freqs[i], then freqs[j]
          boot(to);
          si5351_set_frequency(freqs[i], AUTO_POWER);
          si5351_set_frequency(freqs[j], AUTO_POWER);
          uint8_t want[256]; memcpy(want, reg, sizeof reg);
          int want_l = codec_l, want_r = codec_r;
          // The same sweeps with the setting changed in between
          boot(from);
          si5351_set_frequency(freqs[i], AUTO_POWER);
          config._band_mode = to;
          si5351_set_band_mode(to);
          si5351_set_frequency(freqs[j], AUTO_POWER);
          cases++;
          int ok_gain = codec_l == want_l && codec_r == want_r;
          int ok_regs = same_freqs(reg, want);
          if (!ok_gain || !ok_regs) {
            if (fails < 12)
              printf("  FAIL %s -> %s: %4u MHz, then %4u MHz: codec gain %d/%d (want %d/%d)%s\n",
                     mode_name[from], mode_name[to], (unsigned)(freqs[i] / 1000000U), (unsigned)(freqs[j] / 1000000U),
                     codec_l, codec_r, want_l, want_r, ok_regs ? "" : ", output frequencies differ");
            fails++;
          }
        }
    }
  if (fails) printf("  %d of %d cases FAILED\n", fails, cases);
  else printf("  all %d cases ok\n", cases);
  printf("%s\n", fails ? "SOME TESTS FAILED" : "ALL PASSED");
  return fails ? 1 : 0;
}
