/*
 * Dude Tested UI screens. Builds each screen's display list from a plain data
 * model (dt_model_t), so the same code draws on the NanoVNA-H4 and on a PC.
 * GPL v3 or later, same as NanoVNA-D.
 */
#pragma once
#include "dt_gfx.h"

// DipStick 2.0 features that are on the H4 only so far. The ports (DT_V2: the NanoVNA-F V2, V3,
// NanoVNA-F and V2_2 builds) are built without them, so their files stay as they are until each
// has been tried on its own hardware.
#ifndef DT_V2
#define DT_CAL_EVERYTHING     // a fourth range in Calibrate: one rough calibration over 1.5 to 1000 MHz
#define DT_ADVICE_GATE        // Antenna Check: no trim advice while the best SWR is still HI (10 or more): the
                              // lowest noisy point of an antenna that matches nowhere is not a dip (#324, found
                              // and fixed on Lite by Slushy90)
#ifndef DT_S21
#define DT_S21                // the PORT 2 screens (Loss / Gain, Filter Check, Choke Check) and the THRU step
#endif
#ifndef DT_RES_MARK
#define DT_RES_MARK           // the Smith and R + jX charts mark where X crosses zero (#76)
#endif
#define DT_CHOKE_JIG          // Choke Check takes the jig out (JIG: the leads joined, then apart)
#endif

typedef struct {
  const char *name;
  dt_color_t bg, panel, text, strong, muted, para, border, rule, accent, accent_text,
             on_accent, good, warn, trace_color, band_fill, two_line;
} dt_theme_t;

#define DT_THEME_COUNT 5
extern const dt_theme_t dt_themes[DT_THEME_COUNT];

enum {
  DT_SCR_MENU = 0,     // main menu
  DT_SCR_CHECK,        // antenna check
  DT_SCR_LIST,         // generic list (band groups, bands, calibration setup, settings)
  DT_SCR_CAL_STEP,     // calibration: attach OPEN / SHORT / LOAD
  DT_SCR_CAL_DONE,     // calibration saved
  DT_SCR_ABOUT,        // version and credits
  DT_SCR_TUNE,         // one frequency, live
  DT_SCR_KEYPAD,       // type a frequency
  DT_SCR_CHART,        // SWR, Smith or R / X chart with a marker
  DT_SCR_CABLE,        // cable length, loss and far end
  DT_SCR_HELP,         // help text for a screen (note), paragraphs split by '\n'
  DT_SCR_COAXT,        // Coax Test: length, open, short, Z0 and VF
  DT_SCR_FILTER,       // Filter Check: what the filter between the ports passes and blocks (DT_S21)
};

enum { DT_CHART_SWR = 0, DT_CHART_SMITH, DT_CHART_RX, DT_CHART_COUNT,
       DT_CHART_LOSS = DT_CHART_COUNT };   // Loss / Gain through PORT 2: not one of the charts the CHART key steps through

// Analyzer result flags (same meaning as in dt_analyzer.c)
#define DTM_DIP_BELOW  0x01
#define DTM_DIP_ABOVE  0x02
#define DTM_BW_VALID   0x04
#define DTM_BW_EDGE_LO 0x08
#define DTM_BW_EDGE_HI 0x10
#define DTM_FLAT       0x20
#define DTM_OPEN       0x40
#define DTM_VALID      0x80

#define DT_LIST_MAX   12
extern uint8_t dt_help_clipped;      // set by the last help page drawn if any of its text did not make it
#define DT_COAX_LIST_MAX 12          // Cable Check selector: one row per coax type
// Glyphs outside ASCII in the DipStick fonts
#define OHM    "\x7f"
#define MDOT   "\x80"
#define MINUS  "\x81"
#define NDASH  "\x83"

// What Filter Check found (the numbers of DT_FILT_* in nanovna.h, which this file does not see)
#define DTM_FILT_NOSIG 1
#define DTM_FILT_FLAT  2
#define DTM_FILT_BAND  3
#define DTM_FILT_LOW   4
#define DTM_FILT_HIGH  5
#define DTM_FILT_NOTCH 6

#define DT_CURVE_MAX  64
#define DT_CHART_MAX  101
#define DT_RES_MAX    4             // resonances marked on a chart (DT_RES_MARK)
#define DT_RES_DEAD   0.02f         // |gamma imag| that counts as neither sign: about 2 ohm of X at 50 ohm

typedef struct {
  const char *label;
  const char *value;     // right-hand text, may be NULL
  uint8_t value_good;    // draw value in the "good" color
  uint8_t value_warn;    // draw value in the "warn" color
  uint8_t stars;         // 1-5: star rating drawn left of the value, 0 none
} dt_item_t;

typedef struct {
  uint8_t screen, theme;
  // status bar
  const char *title;           // e.g. "ANTENNA CHECK"
  const char *band;            // e.g. "20m" or NULL
  int8_t cal;                  // 1 ok, 2 starter (approximate), 0 none, -1 not shown
  uint8_t help;                // a help page exists: tap the title for it
  uint8_t z75;                 // 75 ohm reference in use
  int8_t battery;              // percent, -1 unknown
  // keys along the bottom (up to 5, last one is the main action); NULL = unused.
  // DT_KEY_DOWN / DT_KEY_UP draw as a triangle instead of text.
  const char *keys[5];
  uint8_t key_wide_last;       // 1: the main action (last in keys[]) takes double width
  // antenna check
  uint8_t flags;
  float swr, r, x, swr_edge_lo, swr_edge_hi;   // swr: best (at the dip); r, x: at the dip
  float t_swr, t_r, t_x;       // at the target frequency (the big number and the impedance row)
  uint32_t f_dip, bw, target, f0, f1, band_lo, band_hi;
  const char *mode;            // operating mode under TARGET (CW / SSB / ...), or NULL
  float curve[DT_CURVE_MAX];   // SWR across the sweep
  uint8_t curve_n;
  uint8_t stamp;               // DUDE APPROVED easter egg visible
  uint8_t uncal;               // no calibration loaded: show a warning instead of the trim hint
  uint8_t stars;               // star rating of the dip, 0 none
  // saved result drawn under the live curve (compare)
  const uint16_t *ref_curve;   // SWR x100 per point, NULL = none
  uint8_t ref_n;
  uint32_t ref_f0, ref_f1;
  const char *ref_label;       // e.g. "#3  1.20 @ 14.050"
  // tune mode (uses swr, r, x, uncal; flags DTM_VALID / DTM_OPEN)
  uint32_t tune_f, tune_step;
  float tune_best;             // lowest SWR seen at this frequency, 0 = none
  // charts (also use f0, f1, band_lo, band_hi; marker values in swr, r, x)
  uint8_t chart, chart_n, mk;  // chart type, samples, marker sample
  uint32_t mk_f;               // marker frequency
  float ca[DT_CHART_MAX];      // SWR / gamma real / R
  float cb[DT_CHART_MAX];      // -    / gamma imag / X
#ifdef DT_RES_MARK
  // Smith and R + jX: where X crosses zero (#76). The line under the chart describes res_sel,
  // the one nearest the marker.
  uint8_t res_n, res_sel;
  float res_x[DT_RES_MAX];     // where: Smith, gamma (on the real axis); R + jX, 0 to 1 along the sweep
  uint32_t res_f;
  float res_r, res_swr;
#endif
  // cable check
  uint8_t cab_flags;           // DT_CABLE_* (0 = not measured yet), plus busy below
  uint8_t cab_busy, cab_feet, cab_nocal;
  float cab_len;               // metres
  float cab_vf;
  const char *cab_coax;
  float cab_loss_hf, cab_loss_vhf;   // dB one way at 28 and 146 MHz, < 0 = not measured
  const char *cab_band;        // band in use, for the "LOSS ON" row (NULL: none or not measured)
  float cab_loss_band;
  uint8_t cab_band_hf;         // the band in use is below 45 MHz
  // coax selector pushed up over the rows (coax_open)
  uint8_t coax_open, coax_n, coax_sel;
  const char *coax_name[DT_COAX_LIST_MAX];
  float coax_vf[DT_COAX_LIST_MAX];
  // custom velocity factor keypad (0.XX, the leading 0. is fixed)
  uint8_t vf_edit, vf_n, vf_d0, vf_d1, vf_key, vf_err;
  // coax test
  uint8_t cx_step, cx_busy;    // 0 length, 1 open, 2 short, 3 results
  const char *cx_len;          // real length typed so far, e.g. "50.0", or NULL = not given
  const char *cx_unit, *cx_stepv;   // "ft" / "m", the jog step e.g. "1 ft"
  const char *cx_msg;          // a warning for this step, or NULL
  float cx_z0, cx_vf, cx_delay; // results: Z0 (0 = couldn't tell), VF (0 = no length), one-way delay s
  // keypad
  const char *kp_text;         // digits typed so far
  const char *kp_err;          // why the last entry was refused, or NULL
  // list screens (menu, bands, setup, settings)
  dt_item_t items[DT_LIST_MAX];
  uint8_t n_items, sel, numbered;
  const char *note;            // description under the list
#ifdef DT_FV2
  const char *owner;           // main menu: call sign line above the keys, or NULL (not on the H4: its RAM is nearly full)
#endif
  // calibration
  uint8_t cal_step;            // 0 open, 1 short, 2 load
  uint8_t cal_done_mask;       // bit per finished step
  uint8_t cal_save_bad;        // the calibration did not read back from flash
  uint8_t cal_warn;            // 0 none, else what the part reads like: 1 open, 2 short, 3 load; 4 the OPEN step was a load
  uint8_t cal_busy;            // measuring now
  const char *cal_name;        // e.g. "HF ALL"
  uint32_t cal_lo, cal_hi;
  uint16_t cal_points;
  const char *cal_bands;       // e.g. "160m - 10m"
  const char *cal_band_list[12];
  uint8_t cal_band_n;
#ifdef DT_CAL_EVERYTHING
  uint8_t cal_rough;           // the calibration just saved is Everything: used only where no other reaches
#endif
#ifdef DT_S21
  uint8_t cal_thru;            // the calibration has the THRU step (cal done), or is at it (cal step 3)
  // PORT 2 screens. need: 0 ready, 1 the band's calibration has no THRU step, 2 no calibration at all
  uint8_t s21_need;
  const char *s21_cal;         // need 1: the calibration the THRU step would be added to
  // Loss / Gain (a chart: also f0, f1, band_lo, band_hi, chart_n, ca[], mk, mk_f)
  float loss_mk, loss_pk;      // dB at the marker; the least loss in the sweep
  uint32_t loss_pk_f;
  // Filter Check
  uint8_t fl_state, fl_busy;   // 0 not measured yet, 1 measured
  uint8_t fl_type;             // DT_FILT_* (dt_analyzer.c)
  uint8_t fl_inside;           // the band in use is inside the passband
  float fl_loss;               // dB through it in the band in use (negative: a loss)
  float fl_peak;               // the least loss anywhere, or a notch's depth
  uint32_t fl_lo, fl_hi, fl_f; // the 3 dB edges; a notch's deepest point
  float fl_blk[3];             // dB at half, twice and three times the band's center; above 0: not in the sweep
  const char *fl_blk_name[3];  // "80m  3.575 MHz"
#endif
  // about
  const char *version;
#ifndef DT_V2
  const char *build;           // "2026-12-15 20:07" (UTC), or NULL: what tells one build from another
#endif
} dt_model_t;

// Build the display list for the model's screen (call dt_gfx_render after)
void dt_screen_build(const dt_model_t *m);

// Layout constants shared with touch handling
// DT_SMALL: the 2.8" V2_2 panel (240 x 320 portrait). Same pixel pitch as the
// 4" panels (~143 PPI), so type keeps its size and the layout loses rows instead.
#define DT_SMALL      (DT_H < 400)
#if DT_SMALL
int dt_help_pages(const char *note);   // pages the help text takes (the help screen draws page m->sel)
#endif
#define DT_STATUS_H   22
#ifdef DT_FV2
#define DT_KEYS_Y     468                            // taller keys (64 against 36) and 24 more lines for lists, notes and help
#elif DT_SMALL
#define DT_KEYS_Y     (DT_H - 36)                    // 2.8" V2_2: the same 36-line keys, at the bottom
#else
#define DT_KEYS_Y     444
#endif
#define DT_KEYS_H     (DT_H - DT_KEYS_Y)
#define DT_MENU_ROW_H 36
#define DT_HERO_H     (DT_SMALL ? 92 : 100)               // big-number card
#define DT_CHOKE_ROW_H 30   // Choke Check's twelve rows, with room for its note under them
#define DT_CAL_ROWS_Y 224                             // calibration steps: the rows OPEN, SHORT, LOAD
#define DT_CAL_ROW_H  38
#define DT_CHECK_ROW_H    29                              // Antenna Check detail rows
#if DT_SMALL                                              // BAND EDGES is dropped: TARGET is row 4
#define DT_CHECK_TARGET_Y (DT_STATUS_H + DT_HERO_H + 3 * DT_CHECK_ROW_H)
#else
#define DT_CHECK_TARGET_Y (DT_STATUS_H + 100 + 4 * DT_CHECK_ROW_H)   // the TARGET row
#endif
#define DT_CHECK_MODE_H   24                              // indented MODE sub-row under TARGET
#define DT_CHECK_MODE_Y   (DT_CHECK_TARGET_Y + DT_CHECK_ROW_H)
#define DT_CABLE_LEN_H    (DT_SMALL ? 92 : 100)           // Cable Check length card
#define DT_CABLE_COAX_Y   (DT_STATUS_H + DT_CABLE_LEN_H)  // the COAX row under it
// Coax row under a touch while the selector is open: 0..n-1,
// -1 on the box but not a row (the heading), -2 outside the box
int dt_coax_hit(const dt_model_t *m, int x, int y);
// Charts: plot area (SWR and R/X use a frame inside it, Smith the whole height)
#if DT_SMALL
#define DT_CHART_Y    96
#define DT_CHART_H    188
#define DT_CHART_PX   10
#define DT_CHART_PY   (DT_CHART_Y + 4)
#define DT_CHART_PW   220
#define DT_CHART_PH   162
#else
#define DT_CHART_Y    116
#define DT_CHART_H    296
#define DT_CHART_PX   12                                // SWR, R/X frame
#define DT_CHART_PY   (DT_CHART_Y + 4)
#define DT_CHART_PW   296
#define DT_CHART_PH   270
#endif
// Sample nearest a touch on the chart, or -1
int dt_chart_hit(const dt_model_t *m, int x, int y);

// Frequency keypad: 3 x 4 grid of 1-9, ".", 0, backspace
#define DT_KP_LEN     10
#define DT_KP_MIN     10000                             // 10 kHz
#define DT_KP_Y       (DT_SMALL ? 100 : 128)
#define DT_KP_ROW_H   (DT_SMALL ? 46 : 76)
// Key under a touch: '0'-'9', '.', '<' (backspace) or 0 for none
char dt_kp_key_at(int x, int y);
// Custom velocity-factor keypad (same grid): 0..11, or -1
int dt_vf_key_at(int x, int y);
#define DT_KEY_DOWN   "\x01"
#define DT_KEY_UP     "\x02"
#define DT_LIST_ROW_H (DT_SMALL ? 30 : 38)
// Which soft key a touch at x falls on (0..3), given the model's key layout
// Star rating for a band's best SWR: 5 at 1.2 or lower, 4 to 1.5, 3 to 2.0,
// 2 to 2.5, 1 to 3.0, 0 above 3
int dt_stars(float swr);
int dt_key_at(const dt_model_t *m, int x);

// Number formatting without printf (keeps float printf code out of flash)
char *dt_fmt_uint(char *p, uint32_t v);
char *dt_fmt_fixed(char *p, float v, int decimals);
char *dt_fmt_freq(char *p, uint32_t hz);     // "14.050 MHz", "595 kHz"
