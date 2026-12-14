/*
 * DipStick for the original NanoVNA-F: hardware probe.
 *
 * For finding out how a board is wired when it differs from the maker's public source, such as the
 * DeepVNA 101 on hardware 3.2, where the knob's turn and the battery reading do not work (issue #52).
 *
 * It only reads. It shows the level of every pin of the processor and which pins change while the
 * knob is turned, and the voltage on every analog input, so the one that follows the battery can be
 * found by plugging in the charger. It does not measure antennas, it does not start the signal
 * chips, it changes the mode of no pin beyond what the hardware check already sets up, and it never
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
static uint16_t moved[5];                         /* pins that changed level since the last clear */
static uint16_t count[5][16];                     /* and how many times */
static int adc_first[16], adc_now[16];

static void clear_all(void) {
  memset(moved, 0, sizeof moved);
  memset(count, 0, sizeof count);
  for (int c = 0; c < 16; c++) adc_first[c] = adc_now[c];
}

/* Watch every pin for a while without drawing: the screen's own bus lines stand still meanwhile,
 * so anything that changes here was changed from outside. */
static void watch_pins(uint32_t ms) {
  uint16_t prev[5];
  for (int i = 0; i < 5; i++) prev[i] = (uint16_t)G_IDR(port_base[i]);
  uint32_t t0 = now_ms();
  while (now_ms() - t0 < ms)
    for (int i = 0; i < 5; i++) {
      uint16_t v = (uint16_t)G_IDR(port_base[i]), d = (uint16_t)(v ^ prev[i]);
      if (!d) continue;
      prev[i] = v;
      moved[i] |= d;
      for (int b = 0; b < 16; b++)
        if (((d >> b) & 1) && count[i][b] < 9999) count[i][b]++;
    }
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

  char b[64], *p;
  fill(0, 0, LCD_W, LCD_H, C_BG);
  fill(0, 0, LCD_W, 2, C_ACCENT); fill(0, LCD_H - 2, LCD_W, 2, C_ACCENT);
  fill(0, 0, 2, LCD_H, C_ACCENT); fill(LCD_W - 2, 0, 2, LCD_H, C_ACCENT);
  text(LCD_W / 2, 40, &dt_font_big, C_ACCENT, C_BG, 1, "DipStick for the NanoVNA-F");
  text(LCD_W / 2, 78, &dt_font_body, C_TEXT, C_BG, 1, "Hardware probe " F_PROBE_VERSION ": it only reads");

  row_y = 116;
  p = fmt_hex(b, SCB_CPUID, 8); *p++ = ' '; *p++ = ' '; p = fmt_int(p, FLASH_KB); memcpy(p, " KB", 4);
  row("Processor / flash", b, C_TEXT);
  p = fmt_hex(b, lcd_id[0], 2); *p++ = ' '; p = fmt_hex(p, lcd_id[1], 2); *p++ = ' '; fmt_hex(p, lcd_id[2], 2);
  row("Screen ID", b, C_TEXT);
  int live_y = row_y;

  int y = LCD_H - 196;
  text(LCD_W / 2, y,       &dt_font_small, C_TEXT,  C_BG, 1, "1. Press the knob once: that clears MOVED.");
  text(LCD_W / 2, y + 24,  &dt_font_small, C_TEXT,  C_BG, 1, "2. Turn the knob slowly one way, then the other.");
  text(LCD_W / 2, y + 48,  &dt_font_small, C_TEXT,  C_BG, 1, "3. Plug in the charger and wait ten seconds.");
  text(LCD_W / 2, y + 72,  &dt_font_small, C_TEXT,  C_BG, 1, "4. Post a photo after each step in issue 52.");
  text(LCD_W / 2, y + 104, &dt_font_small, C_MUTED, C_BG, 1, "Nothing was written to the unit. To go back:");
  text(LCD_W / 2, y + 126, &dt_font_small, C_MUTED, C_BG, 1, "hold the middle key while switching on and copy");
  text(LCD_W / 2, y + 148, &dt_font_small, C_MUTED, C_BG, 1, "the stock update.bin and update.all to the drive.");

  for (int c = 0; c < 16; c++) adc_now[c] = adc_mv(c);
  clear_all();
  int clears = 0, mid_was = 0;
  static const char pname[5] = {'A', 'B', 'C', 'D', 'E'};
  for (;;) {
    watch_pins(150);
    for (int c = 0; c < 16; c++) adc_now[c] = adc_mv(c);
    int k = buttons(), mid = (k & BTN_MID) != 0;
    if (mid_was && !mid) { clear_all(); clears++; }   /* on letting go, so the press itself is not counted */
    mid_was = mid;

    row_y = live_y;
    /* Every pin's level now, and which changed since the last clear (one hex digit is four pins) */
    for (int i = 0; i < 5; i++) {
      char l[8] = "Port A";
      l[5] = pname[i];
      p = b; memcpy(p, "NOW ", 4); p += 4;
      p = fmt_hex(p, (uint16_t)G_IDR(port_base[i]), 4);
      memcpy(p, "  MOVED ", 8); p += 8;
      fmt_hex(p, moved[i], 4);
      row(l, b, moved[i] ? C_ACCENT : C_TEXT);
    }
    /* The pins that moved, by name, with how many times: three fit, the rest are counted */
    p = b; int n = 0, more = 0;
    for (int i = 0; i < 5; i++)
      for (int bit = 0; bit < 16; bit++) {
        if (!((moved[i] >> bit) & 1)) continue;
        if (n == 3) { more++; continue; }
        *p++ = pname[i]; p = fmt_int(p, bit); *p++ = 'X'; p = fmt_int(p, count[i][bit]); *p++ = ' ';
        n++;
      }
    if (!n) memcpy(b, "NONE YET", 9);
    else if (more) { *p++ = '+'; fmt_int(p, more); }
    else *--p = 0;
    row("Moved pins", b, n ? C_ACCENT : C_TEXT);
    p = b;
    memcpy(p, k & BTN_LEFT ? "LEFT " : "---- ", 5); p += 5;
    memcpy(p, k & BTN_MID ? "MID " : "--- ", 4); p += 4;
    memcpy(p, k & BTN_RIGHT ? "RIGHT" : "-----", 6);
    row("Keys as wired now", b, k ? C_ACCENT : C_TEXT);

    /* Every analog input in mV: PA0 to PA7 are channels 0 to 7, PB0 PB1 are 8 9, PC0 to PC5 are 10 to 15 */
    static const char *const an[4] = {"PA0-PA3 mV", "PA4-PA7 mV", "PB0 PB1 PC0 PC1", "PC2-PC5 mV"};
    for (int g = 0; g < 4; g++) {
      p = b;
      for (int c = g * 4; c < g * 4 + 4; c++) { p = fmt_int(p, adc_now[c]); *p++ = ' '; }
      *--p = 0;
      row(an[g], b, C_TEXT);
    }
    /* The input that moved most since the last clear: the battery's, once the charger goes in */
    int best = 0, bd = 0;
    for (int c = 0; c < 16; c++) {
      int d = adc_now[c] - adc_first[c];
      if (d < 0) d = -d;
      if (d > bd) { bd = d; best = c; }
    }
    p = b;
    *p++ = 'P'; *p++ = best < 8 ? 'A' : best < 10 ? 'B' : 'C';
    p = fmt_int(p, best < 8 ? best : best < 10 ? best - 8 : best - 10);
    *p++ = ' '; p = fmt_int(p, adc_first[best]); memcpy(p, " TO ", 4); p += 4; fmt_int(p, adc_now[best]);
    row("Analog moved most", b, bd > 60 ? C_ACCENT : C_TEXT);
    p = fmt_int(b, clears); memcpy(p, " CLEARS  ", 9); p += 9;
    p = fmt_int(p, (int32_t)(now_ms() / 1000u)); memcpy(p, " S", 3);
    row("Running for", b, C_TEXT);
  }
}
