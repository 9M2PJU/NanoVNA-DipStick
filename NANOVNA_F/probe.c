/*
 * DipStick for the original NanoVNA-F: hardware probe.
 *
 * For finding out how a board is wired when it differs from the maker's public source, such as the
 * DeepVNA 101 on hardware 3.2, where the knob's turn does not work, and hardware 3.1 and 3.2, where
 * the battery reads 0% (issue #52).
 *
 * Probe 1 only read the pins. That could not see a switch on a pin with nothing holding it at a
 * level, and such pins flickered by themselves. Probe 2 puts the processor's own weak pull-up, then
 * its weak pull-down (about 40 kilohms), on every pin the firmware does not use, and shows which
 * pins something outside holds high or low and which pins change while the knob is turned. It also
 * reads the battery pin with PA15 low and with PA15 high. A weak pull cannot harm a pin that another
 * part is driving. It does not measure antennas, it does not start the signal chips, and it never
 * writes to the unit's flash or to its update drive. GPL v3 or later, like DipStick.
 */
#include <string.h>
#include "hw.h"

#define SCB_VTOR   REG(0xE000ED08)
#define SCB_CPUID  REG(0xE000ED00)
#define NVIC_ICER(n) REG(0xE000E180 + 4 * (n))
#define NVIC_ICPR(n) REG(0xE000E280 + 4 * (n))
#define SYST_CSR   REG(0xE000E010)
#define FLASH_KB   (*(volatile uint16_t *)0x1FFFF7E0)

#ifndef F_PROBE_VERSION
#define F_PROBE_VERSION "?"
#endif

/* ---- the second converter, one channel at a time (bat_init has switched it on) ---- */
#define ADC2_SR    REG(0x40012800)
#define ADC2_CR2   REG(0x40012808)
#define ADC2_SMPR1 REG(0x4001280C)
#define ADC2_SMPR2 REG(0x40012810)
#define ADC2_SQR3  REG(0x40012834)
#define ADC2_DR    REG(0x4001284C)
static int adc_mv(int ch) {
  int sum = 0;
  ADC2_SQR3 = (uint32_t)ch;
  for (int k = 0; k < 5; k++) {
    ADC2_SR = 0;
    ADC2_CR2 |= 1u << 22;
    for (int w = 0; w < 200000 && !(ADC2_SR & 2); w++) { }
    int v = ADC2_DR & 0xFFF;
    if (k) sum += v;                              /* the first one after a channel change is thrown away */
  }
  return sum / 4 * 3300 / 4095;
}

/* ---- drawing ---- */
#define LINE 30
static int row_y;
static void row(const char *label, const char *value, uint16_t colour) {
  fill(0, row_y - 4, LCD_W, LINE, C_BG);
  text(16, row_y, &dt_font_body, C_MUTED, C_BG, 0, label);
  text(LCD_W - 16, row_y, &dt_font_body, colour, C_BG, 2, value);
  row_y += LINE;
}

__attribute__((noreturn)) void fault_show(const uint32_t *frame) {
  char b[40] = "at ", *p = b + 3;
  if ((uint32_t)frame >= 0x20000000u && (uint32_t)frame <= 0x20007FE0u) p = fmt_hex(p, frame[6], 8);
  memcpy(p, "  cause ", 8);
  fmt_hex(p + 8, REG(0xE000ED28), 8);
  fill(0, 0, LCD_W, LCD_H, C_BG);
  text(LCD_W / 2, 320, &dt_font_big, C_BAD, C_BG, 1, "The probe stopped");
  text(LCD_W / 2, 370, &dt_font_body, C_TEXT, C_BG, 1, b);
  text(LCD_W / 2, 420, &dt_font_body, C_MUTED, C_BG, 1, "Please post a photo of this screen.");
  for (;;) delay_ms(100);
}

static const uint32_t port_base[5] = {GPIOA, GPIOB, GPIOC, GPIOD, GPIOE};
static const char pname[5] = {'A', 'B', 'C', 'D', 'E'};
static uint16_t cand[5];                          /* pins the firmware left as plain inputs: the ones tested */
static uint16_t held_hi[5], held_lo[5];           /* high although pulled down; low although pulled up */
static uint16_t moved_up[5], moved_dn[5];         /* changed while pulled up; while pulled down */
static uint16_t count[5][16];
static int adc_now[16], bat_lo, bat_hi;

static void clear_all(void) {
  memset(moved_up, 0, sizeof moved_up);
  memset(moved_dn, 0, sizeof moved_dn);
  memset(count, 0, sizeof count);
}

/* mode: 0x4 plain input, 0x8 input with a pull (up when `up`, else down) */
static void set_cand(uint32_t mode, int up) {
  for (int i = 0; i < 5; i++)
    for (int b = 0; b < 16; b++) {
      if (!((cand[i] >> b) & 1)) continue;
      if (mode == 0x8) { if (up) PIN_HI(port_base[i], b); else PIN_LO(port_base[i], b); }
      pin_mode(port_base[i], b, mode);
    }
}

/* Watch the tested pins for a while without drawing, and note which change */
static void watch_pins(uint32_t ms, uint16_t *moved) {
  uint16_t prev[5];
  for (int i = 0; i < 5; i++) prev[i] = (uint16_t)G_IDR(port_base[i]) & cand[i];
  uint32_t t0 = now_ms();
  while (now_ms() - t0 < ms)
    for (int i = 0; i < 5; i++) {
      uint16_t v = (uint16_t)G_IDR(port_base[i]) & cand[i], d = (uint16_t)(v ^ prev[i]);
      if (!d) continue;
      prev[i] = v;
      moved[i] |= d;
      for (int b = 0; b < 16; b++)
        if (((d >> b) & 1) && count[i][b] < 9999) count[i][b]++;
    }
}

static void names(char *b, const uint16_t *mask, int with_count) {
  char *p = b; int n = 0, more = 0;
  for (int i = 0; i < 5; i++)
    for (int bit = 0; bit < 16; bit++) {
      if (!((mask[i] >> bit) & 1)) continue;
      if (n == (with_count ? 3 : 6)) { more++; continue; }
      *p++ = pname[i]; p = fmt_int(p, bit);
      if (with_count) { *p++ = 'X'; p = fmt_int(p, count[i][bit]); }
      *p++ = ' ';
      n++;
    }
  if (!n) memcpy(b, "NONE", 5);
  else if (more) { *p++ = '+'; fmt_int(p, more); }
  else *--p = 0;
}

int main(void) {
  __asm volatile ("cpsid i");
  for (int n = 0; n < 3; n++) { NVIC_ICER(n) = 0xFFFFFFFF; NVIC_ICPR(n) = 0xFFFFFFFF; }
  SYST_CSR = 0;
  SCB_VTOR = 0x08010000;
  hw_clock_init();
  hw_gpio_init();
  lcd_init();
  time_init();
  bat_init();
  ADC2_SMPR1 = 0x00FFFFFFu;                      /* channels 10 to 17: longest sample time */
  ADC2_SMPR2 = 0x3FFFFFFFu;                      /* channels 0 to 9 */

  /* The pins to test: every pin still a plain input, as the processor leaves a pin nothing has set up.
     Not the debug pins (PA13, PA14), USB (PA11, PA12), the battery switch (PA15) or the crystal (PC14, PC15). */
  for (int i = 0; i < 5; i++)
    for (int b = 0; b < 16; b++) {
      uint32_t cr = b < 8 ? G_CRL(port_base[i]) : G_CRH(port_base[i]);
      if (((cr >> ((b & 7) * 4)) & 0xF) == 0x4) cand[i] |= (uint16_t)(1u << b);
    }
  cand[0] &= (uint16_t)~((1u << 11) | (1u << 12) | (1u << 13) | (1u << 14) | (1u << 15));
  cand[2] &= (uint16_t)~((1u << 14) | (1u << 15));
  /* Probe 3: the three key pins too (PC7, PC8, PC9). DipStick holds them low and waits for a high,
     as the 3.1 board's keys need. If the 3.2 knob is a rotary encoder that switches these pins to
     ground, it can only show while they are pulled up. */
  cand[2] |= (uint16_t)((1u << 7) | (1u << 8) | (1u << 9));

  char b[64], *p;
  fill(0, 0, LCD_W, LCD_H, C_BG);
  fill(0, 0, LCD_W, 2, C_ACCENT); fill(0, LCD_H - 2, LCD_W, 2, C_ACCENT);
  fill(0, 0, 2, LCD_H, C_ACCENT); fill(LCD_W - 2, 0, 2, LCD_H, C_ACCENT);
  text(LCD_W / 2, 40, &dt_font_big, C_ACCENT, C_BG, 1, "DipStick for the NanoVNA-F");
  text(LCD_W / 2, 78, &dt_font_body, C_TEXT, C_BG, 1, "Hardware probe " F_PROBE_VERSION);

  row_y = 112;
  p = fmt_hex(b, SCB_CPUID, 8); *p++ = ' '; *p++ = ' '; p = fmt_int(p, FLASH_KB); memcpy(p, " KB", 4);
  row("Processor / flash", b, C_TEXT);
  p = fmt_hex(b, lcd_id[0], 2); *p++ = ' '; p = fmt_hex(p, lcd_id[1], 2); *p++ = ' '; fmt_hex(p, lcd_id[2], 2);
  row("Screen ID", b, C_TEXT);
  int live_y = row_y;

  int y = LCD_H - 150;
  text(LCD_W / 2, y,       &dt_font_small, C_TEXT,  C_BG, 1, "1. Switch on and do not touch the knob for 5 s.");
  text(LCD_W / 2, y + 22,  &dt_font_small, C_TEXT,  C_BG, 1, "2. Turn it slowly, five clicks each way. No press.");
  text(LCD_W / 2, y + 44,  &dt_font_small, C_TEXT,  C_BG, 1, "3. Post a photo in issue 52. Then press the knob");
  text(LCD_W / 2, y + 66,  &dt_font_small, C_TEXT,  C_BG, 1, "three times and post one more photo.");
  text(LCD_W / 2, y + 96,  &dt_font_small, C_MUTED, C_BG, 1, "Nothing was written to the unit. To go back, use");
  text(LCD_W / 2, y + 118, &dt_font_small, C_MUTED, C_BG, 1, "the stock update.bin and update.all as usual.");

  clear_all();
  for (;;) {
    /* Battery pin with the switch pin low, then high; then PA15 back to a plain input */
    PIN_LO(GPIOA, 15); pin_mode(GPIOA, 15, PM_OUT2); delay_ms(15); bat_lo = adc_mv(10);
    PIN_HI(GPIOA, 15); delay_ms(15); bat_hi = adc_mv(10);
    pin_mode(GPIOA, 15, 0x4);
    /* Analog inputs with no pull on the tested pins */
    set_cand(0x4, 0); delay_ms(3);
    for (int c = 0; c < 16; c++) adc_now[c] = adc_mv(c);
    /* Pulled up: what stays low is held low from outside. Then pulled down: what stays high is held high. */
    set_cand(0x8, 1); delay_ms(3);
    for (int i = 0; i < 5; i++) held_lo[i] = (uint16_t)(~G_IDR(port_base[i]) & cand[i]);
    watch_pins(140, moved_up);
    set_cand(0x8, 0); delay_ms(3);
    for (int i = 0; i < 5; i++) held_hi[i] = (uint16_t)(G_IDR(port_base[i]) & cand[i]);
    watch_pins(140, moved_dn);

    int k = buttons();                                /* read while the key pins are pulled down, as DipStick reads them */

    row_y = live_y;
    for (int i = 0; i < 5; i++) {                     /* one hex digit is four pins */
      char l[8] = "Port A";
      l[5] = pname[i];
      p = b; memcpy(p, "HI ", 3); p += 3; p = fmt_hex(p, held_hi[i], 4);
      memcpy(p, " LO ", 4); p += 4; p = fmt_hex(p, held_lo[i], 4);
      memcpy(p, " MOVED ", 7); p += 7; fmt_hex(p, (uint16_t)(moved_up[i] | moved_dn[i]), 4);
      row(l, b, (moved_up[i] | moved_dn[i]) ? C_ACCENT : C_TEXT);
    }
    names(b, moved_up, 1); row("Moved, up", b, b[0] != 'N' ? C_ACCENT : C_TEXT);
    names(b, moved_dn, 1); row("Moved, down", b, b[0] != 'N' ? C_ACCENT : C_TEXT);
    names(b, held_lo, 0);  row("Held low", b, C_TEXT);
    p = b;
    memcpy(p, k & BTN_LEFT ? "LEFT " : "---- ", 5); p += 5;
    memcpy(p, k & BTN_MID ? "MID " : "--- ", 4); p += 4;
    memcpy(p, k & BTN_RIGHT ? "RIGHT" : "-----", 6);
    row("Keys as wired now", b, k ? C_ACCENT : C_TEXT);
    p = b; memcpy(p, "LOW ", 4); p += 4; p = fmt_int(p, bat_lo); memcpy(p, "  HIGH ", 7); p += 7; fmt_int(p, bat_hi);
    row("PC0 mV, PA15", b, (bat_lo > 1200 || bat_hi > 1200) ? C_ACCENT : C_TEXT);
    /* Every analog input in mV: PA0 to PA7 are channels 0 to 7, PB0 PB1 are 8 9, PC0 to PC5 are 10 to 15 */
    static const char *const an[4] = {"PA0-PA3 mV", "PA4-PA7 mV", "PB0 PB1 PC0 PC1", "PC2-PC5 mV"};
    for (int g = 0; g < 4; g++) {
      p = b;
      for (int c = g * 4; c < g * 4 + 4; c++) { p = fmt_int(p, adc_now[c]); *p++ = ' '; }
      *--p = 0;
      row(an[g], b, C_TEXT);
    }
    p = fmt_int(b, (int32_t)(now_ms() / 1000u)); memcpy(p, " S", 3);
    row("Running for", b, C_TEXT);
  }
}
