/*
 * PC simulator for DipStick Lite (2.8" NanoVNA-H, portrait 240x320).
 * Same simulated antenna, cal parts and coax as dt_sim.c; the stock LCD
 * text and fill functions draw into a framebuffer. Screenshots: out_lite/.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <complex.h>
#include <stddef.h>
#include "golden.h"

//------------------------------------------------------------------------------
// Firmware stand-ins
//------------------------------------------------------------------------------
typedef uint32_t freq_t;
typedef uint32_t systime_t;
#define SWEEP_POINTS_MAX 101
#define DT_HOT               // nanovna.h: -O2 in an -Os build
#define SAVEAREA_MAX 5
#define TRACES_MAX 4
#define LCD_WIDTH 320
#define LCD_HEIGHT 240
#define SPI_BUFFER_SIZE 2048
#define INFINITY_F INFINITY
#define vna_isinff(x) isinf(x)
#define vna_sqrtf(x) sqrtf(x)
#define MS2ST(ms) ((systime_t)(ms))
#define __DT_ANALYZER__
#define __DT_UI__
#define __LCD_BRIGHTNESS__
enum { ST_START, ST_STOP, ST_CENTER, ST_SPAN, ST_CW };
#define SWEEP_POINTS_MIN 21
#define FREQUENCY_MIN 600
#define FREQUENCY_MAX 2700000000U
enum { TRC_LOGMAG = 0, TRC_SMITH = 3, TRC_SWR = 6, TRC_R = 9, TRC_X = 10 };
#define MEASURE_NONE 0
#define MEASURE_DT_ANALYZER 7
#define MEASURE_UPD_SWEEP 1
#define CALSTAT_APPLY 0x100
#define CAL_LOAD 0
#define CAL_OPEN 1
#define CAL_SHORT 2
#define CAL_THRU 3
#define CAL_ISOLN 4
#define CALSTAT_ED 0x01
#define CALSTAT_ES 0x20
#define CALSTAT_ER 0x40
#define REDRAW_PLOT 0x01
#define REDRAW_ALL  0x02
#define UI_NORMAL 0
#define OP_LEVER 1
#define OP_TOUCH 2
#define EVT_BUTTON_SINGLE_CLICK 0x01
#define EVT_BUTTON_DOWN_LONG    0x04
#define EVT_UP   0x10
#define EVT_DOWN 0x20
#define EVT_TOUCH_NONE     0
#define EVT_TOUCH_DOWN     1
#define EVT_TOUCH_PRESSED  2
#define EVT_TOUCH_RELEASED 3
#define BUTTON_UP   1
#define BUTTON_DOWN 2
#define BUTTON_PUSH 4
// The stock USB / SERIAL connection flag (config._vna_mode bit) and its toggle
enum { VNA_MODE_CONNECTION = 2 };
enum { VNA_MODE_CLR = 0, VNA_MODE_SET, VNA_MODE_TOGGLE };
static int sim_serial, sim_console_resets;
#define VNA_MODE(x) ((x) == VNA_MODE_CONNECTION ? sim_serial : 0)
static void apply_VNA_mode(int idx, int op) { if (idx == VNA_MODE_CONNECTION && op == VNA_MODE_TOGGLE) { sim_serial ^= 1; sim_console_resets++; } }

typedef struct { freq_t lo, hi; const char *name; } dt_band_t;
#define DT_BAND_COUNT     26
#define DT_BAND_HF_FIRST    0
#define DT_BAND_VU_FIRST   10
#define DT_BAND_LORA_FIRST 16
#define DT_BAND_SVC_FIRST  19
enum {
  DT_MODE_BAND = 0, DT_MODE_CW, DT_MODE_DIGI, DT_MODE_SSB, DT_MODE_AM, DT_MODE_FM, DT_MODE_COUNT
};
enum { DT_ITU_R1 = 1, DT_ITU_R2 = 2, DT_ITU_R3 = 3 };
typedef struct { uint8_t flags, stamp; float swr, r, x; freq_t f_dip, bw_lo, bw_hi; } dt_result_t;
extern const dt_band_t dt_bands[DT_BAND_COUNT];
extern int8_t dt_mode;
extern int8_t dt_itu;
freq_t dt_band_lo(int b);
freq_t dt_band_hi(int b);
freq_t dt_band_center(int b);

typedef struct {
  freq_t _cal_frequency0, _cal_frequency1, _frequency0, _frequency1;
  uint16_t _cal_status, _sweep_points, _cal_sweep_points;
  uint8_t _reserved;
  float _cal_data[5][SWEEP_POINTS_MAX][2];
} properties_t;
#define DT_CAL_IMPORTED 0xD1
#define DT_LOG(...) do {} while (0)
#define DT_CAL_FROM_SD 0xD2
#define DT_CAL_STARTER 0xD3
static struct { uint8_t _reserved; float _cal_data[5][SWEEP_POINTS_MAX][2]; } current_props;
static int import_calls;
static int dt_import_old_cal(void) { import_calls++; return 0; }

static struct { uint8_t _reserved[4]; uint8_t _brightness; uint8_t _band_mode; } config = {{0}, 70, 0};
static int band_mode_set = -1;
static void si5351_set_band_mode(uint16_t t) { band_mode_set = t; }
static properties_t slots[SAVEAREA_MAX]; static bool slot_used[SAVEAREA_MAX];
static uint16_t cal_status; static freq_t cal_frequency0, cal_frequency1; static uint16_t cal_sweep_points;
static float cal_data[5][SWEEP_POINTS_MAX][2];
static freq_t frequency0 = 50000, frequency1 = 900000000; static int sweep_points = 101;
static float measured[2][SWEEP_POINTS_MAX][2];
static struct { bool enabled; int type; } trace[TRACES_MAX] = {{true, 0}, {true, 0}, {false, 0}, {false, 0}};
static int ui_mode = UI_NORMAL, measure_mode, rotation, brightness_set, touch_cal_runs, config_saves;
static uint16_t last_button, operation_requested;
static systime_t sim_now = 1000;
static uint16_t spi_buffer[SPI_BUFFER_SIZE];
static uint32_t scratch[8020 / 4];
static uint8_t fb[320][240][3];   // portrait, as the panel shows it after rotation

static systime_t chVTGetSystemTimeX(void) { return sim_now; }
static void chThdSleepMilliseconds(int ms) { sim_now += ms; }
static freq_t getFrequency(int i) { return frequency0 + (uint64_t)(frequency1 - frequency0) * i / (sweep_points - 1); }
static freq_t getFrequencyStep(void) { return (frequency1 - frequency0) / (sweep_points - 1); }
static freq_t get_sweep_frequency(int t) { return t == ST_CENTER ? frequency0 / 2 + frequency1 / 2 : t == ST_START ? frequency0 : frequency1; }
static float linear(const float *v) { return sqrtf(v[0] * v[0] + v[1] * v[1]); }
#define VNA_PI 3.14159265358979323846f
#define vna_atan2f atan2f
static inline void vna_sincosf(float a, float *sn, float *cs) { a *= 2 * VNA_PI; *sn = sinf(a); *cs = cosf(a); }
#define vna_log10f_x_10(x) (10.0f * log10f(x))
typedef struct { uint8_t flags; float delay; float loss_lo, loss_hi; freq_t f_lo, f_hi; } dt_cable_t;   // as in nanovna.h
#define DT_CABLE_VALID   0x01
#define DT_CABLE_SHORT   0x02
#define DT_CABLE_LOADED  0x04
#define DT_CABLE_ALIAS   0x08
#define DT_CFG_FLAGS_RAW  config._reserved[1]
#define DT_FLAG_Z75       0x10
float dt_port_z(void);
static void dt_rereference(const float *v, float *o);   // in dt_analyzer.c, as on the H4
static float swr(int i, const float *v) { (void)i; float g[2]; dt_rereference(v, g); float x = linear(g); return x > 0.99f ? INFINITY : (1 + x) / (1 - x); }
static float resistance(int i, const float *v) { (void)i; float complex g = v[0] + I * v[1]; return crealf(50 * (1 + g) / (1 - g)); }
static float reactance(int i, const float *v) { (void)i; float complex g = v[0] + I * v[1]; return cimagf(50 * (1 + g) / (1 - g)); }
static void set_trace_type(int t, int ty, int ch) { (void)ch; trace[t].type = ty; }
static void set_trace_enable(int t, bool e) { trace[t].enabled = e; }
static void plot_set_measure_mode(int m) { measure_mode = m; }
static void request_to_redraw(int f) { (void)f; }
static const properties_t *get_properties(int id) { return slot_used[id] ? &slots[id] : NULL; }
// As main.c: a sweep that completed is fresh until update_frequencies() changes what is swept.
// set_sweep_frequency() and load_properties() always call it, set_sweep_points() when the count changes.
static bool dt_sweep_fresh;
static void set_sweep_points(int n) { if (n != sweep_points) dt_sweep_fresh = false; sweep_points = n; }
static void set_sweep_frequency(int t, freq_t f) {
  dt_sweep_fresh = false;
  if (t == ST_CW) { frequency0 = frequency1 = f; return; }
  if (t == ST_START) { frequency0 = f; if (frequency1 < f) frequency1 = f; }
  else { frequency1 = f; if (frequency0 > f) frequency0 = f; }
}
static int load_properties(int id) {
  const properties_t *p = &slots[id];
  dt_sweep_fresh = false;
  cal_status = p->_cal_status; cal_frequency0 = p->_cal_frequency0; cal_frequency1 = p->_cal_frequency1;
  cal_sweep_points = p->_cal_sweep_points; frequency0 = p->_frequency0; frequency1 = p->_frequency1; sweep_points = p->_sweep_points;
  current_props._reserved = p->_reserved;
  return 0;
}
static int sim_flash_bad;              // pretend flash did not keep a calibration
static bool caldata_verify(int id) { return slot_used[id] && !sim_flash_bad; }
static int caldata_save(int id) {
  slots[id] = (properties_t){cal_frequency0, cal_frequency1, frequency0, frequency1, cal_status, sweep_points, cal_sweep_points, current_props._reserved};
  memcpy(slots[id]._cal_data, cal_data, sizeof cal_data);
  slot_used[id] = true;
  return 0;
}
static int sim_vbat = 3950;
static int adc_vbat_read(void) { return sim_vbat; }
static int config_save(void) { config_saves++; return 0; }
static void lcd_set_rotation(uint8_t r) { rotation = r; }
static void lcd_set_flip(bool f) { rotation = f ? 2 : 0; }
static void lcd_setBrightness(int b) { brightness_set = b; }
static void ui_mode_normal(void) { ui_mode = UI_NORMAL; }
// The stock routine waits for a release and takes the point from it: started with
// the finger still on the menu row, its first point would be that tap (issue #19)
static int touch_cal_finger_down;
static int sim_finger_down(void);
static void ui_touch_cal_exec(void) { touch_cal_runs++; if (sim_finger_down()) touch_cal_finger_down++; }
static void *plot_scratch_memory(uint32_t *size) { *size = sizeof scratch; return scratch; }
static void px(int x, int y, uint16_t c);
static void lcd_bulk(int x, int y, int w, int h) {
  for (int r = 0; r < h; r++)
    for (int c = 0; c < w; c++) {
      px(x + c, y + r, spi_buffer[r * w + c]);
    }
}

//------------------------------------------------------------------------------
// Simulated world: an antenna (sum of series-RLC resonances) and the cal parts
//------------------------------------------------------------------------------
enum { PART_ANTENNA, PART_OPEN, PART_SHORT, PART_LOAD, PART_NOTHING, PART_CABLE };
// Cable on PORT 1: length, velocity factor, far end (+1 open, -1 short, 0.1 an antenna), loss k*sqrt(MHz) dB per 10 m
static double cab_len = 10, cab_vf = 0.78, cab_end = 1, cab_k = 0.05, cab_z0 = 50; static int cab_disp;
static int attached = PART_ANTENNA;
static struct { double fr, rr, q; } res[4] = {{14.05e6, 60, 12}}; static int n_res = 1;

static double complex antenna_gamma(double f) {
  // Parallel combination of series resonances (a fan dipole / multiband vertical)
  double complex y = 0;
  for (int k = 0; k < n_res; k++) y += 1.0 / (res[k].rr + I * res[k].rr * res[k].q * (f / res[k].fr - res[k].fr / f));
  double complex z = 1.0 / y;
  return (z - 50) / (z + 50);
}
static double complex part_gamma(int part, double f) {
  switch (part) {
    case PART_OPEN: case PART_NOTHING: return 1;
    case PART_SHORT: return -1;
    case PART_LOAD: return 0;
    case PART_CABLE: {
      double loss_db = cab_k * sqrt(f / 1e6) * cab_len / 10;          // one way
      // Real coax: skin-effect loss comes with an equal extra phase lag (alpha = beta_extra, in nepers)
      double extra = cab_disp * 2 * loss_db / 8.686;
      if (cab_z0 != 50 && (cab_end == 1 || cab_end == -1)) {
        // A line of impedance cab_z0, open or shorted: Zin = Z0 coth(gl) or Z0 tanh(gl)
        double complex gl = loss_db / 8.686 + I * (2 * M_PI * f * cab_len / (cab_vf * 299792458.0) + extra / 2);
        double complex t = ctanh(gl), zin = cab_end > 0 ? cab_z0 / t : cab_z0 * t;
        return (zin - 50) / (zin + 50);
      }
      return cab_end * pow(10, -2 * loss_db / 20) * cexp(-I * (4 * M_PI * f * cab_len / (cab_vf * 299792458.0) + extra));
    }
  }
  return antenna_gamma(f);
}
// Raw (uncalibrated) reading: 0.93 gain and the internal path delay rotate the phase
// weak_uhf: like a real H4 above 900 MHz, where the generator runs on harmonics and the raw signal is far weaker
static int weak_uhf;
// raw_scale: the size of the raw signal differs from unit to unit; one H reads a full reflection as 0.09 (issue #45)
static double raw_scale = 1.0;
// real_h: raw readings recorded from a real 2.8" NanoVNA-H (Lite 0.11) over USB at the OPEN, SHORT and
// LOAD steps of the three calibration ranges. Between the listed points: straight lines.
// load_scale makes the LOAD read that much larger, for a unit with a worse bridge than the one measured.
static int real_h; static double load_scale = 1.0;
static const double h_raw[][7] = {   // Hz, open re im, short re im, load re im
  {1.5e6, 0.6248, 0.0032, -0.8304, -0.0095, 0.0097, -0.0011},
  {31e6, 0.6230, -0.0334, -0.8270, 0.0418, 0.0095, -0.0045},
  {45e6, 0.6218, -0.0458, -0.8219, 0.0543, 0.0093, -0.0090},
  {152.5e6, 0.5972, -0.1442, -0.7843, 0.1633, 0.0056, -0.0285},
  {260e6, 0.5292, -0.2548, -0.6952, 0.2882, -0.0027, -0.0451},
  {367.5e6, 0.4907, -0.3023, -0.6375, 0.3274, -0.0082, -0.0616},
  {475e6, 0.4264, -0.3336, -0.5496, 0.3521, -0.0161, -0.0725},
  {800e6, 0.2262, -0.3586, -0.2644, 0.3333, -0.0285, -0.0907},
  {850e6, 0.1914, -0.3596, -0.2257, 0.3293, -0.0336, -0.0894},
  {900e6, 0.1585, -0.3614, -0.1887, 0.3248, -0.0387, -0.0883},
  {902e6, 0.2252, -0.3724, -0.2376, 0.3229, -0.0315, -0.0992},
  {950e6, 0.2030, -0.3795, -0.2094, 0.3178, -0.0352, -0.0995},
  {1000e6, 0.1746, -0.3858, -0.1798, 0.3106, -0.0393, -0.0990},
};
// A second 2.8" H, far weaker near 1 GHz (a full reflection reads 0.06) and with leakage a third of that:
// raw readings from issue #72, 800 to 1000 MHz, uncalibrated. real_h = 2 replays this one.
static const double h_raw72[][7] = {
  {800e6, -0.0174, -0.0480, -0.0215, 0.0574, -0.0195, 0.0052},
  {820e6, -0.0184, -0.0486, -0.0212, 0.0571, -0.0207, 0.0048},
  {840e6, -0.0203, -0.0485, -0.0219, 0.0575, -0.0214, 0.0054},
  {860e6, -0.0215, -0.0477, -0.0224, 0.0562, -0.0220, 0.0044},
  {880e6, -0.0224, -0.0485, -0.0219, 0.0549, -0.0223, 0.0045},
  {900e6, -0.0234, -0.0486, -0.0224, 0.0542, -0.0226, 0.0032},
  {920e6, -0.0313, -0.0449, -0.0181, 0.0618, -0.0232, 0.0050},
  {940e6, -0.0380, -0.0451, -0.0173, 0.0604, -0.0249, 0.0051},
  {960e6, -0.0312, -0.0482, -0.0170, 0.0639, -0.0267, 0.0054},
  {980e6, -0.0369, -0.0489, -0.0171, 0.0640, -0.0261, 0.0037},
  {1000e6, -0.0383, -0.0530, -0.0177, 0.0656, -0.0259, 0.0090},
};
static double complex h_reading(int col, double f) {
  const double (*h)[7] = real_h == 2 ? h_raw72 : h_raw;
  int n = real_h == 2 ? (int)(sizeof h_raw72 / sizeof h_raw72[0]) : (int)(sizeof h_raw / sizeof h_raw[0]), k = 0;
  while (k < n - 2 && f > h[k + 1][0]) k++;
  double t = (f - h[k][0]) / (h[k + 1][0] - h[k][0]);
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  return (h[k][col] + t * (h[k + 1][col] - h[k][col])) + I * (h[k][col + 1] + t * (h[k + 1][col + 1] - h[k][col + 1]));
}
static double complex raw_reading(int part, double f) {
  if (real_h && part == PART_OPEN) return h_reading(1, f);
  if (real_h && part == PART_SHORT) return h_reading(3, f);
  if (real_h && part == PART_LOAD) return load_scale * h_reading(5, f);
  double gain = weak_uhf && f > 900e6 ? 0.15 : 0.93;
  return raw_scale * (gain * part_gamma(part, f) * cexp(-I * 2 * M_PI * f * 1.2e-9) + 0.02);
}

static int glitch;
static void sim_sweep(void) {
  for (int i = 0; i < sweep_points; i++) {
    double f = getFrequency(i);
    double complex g = (cal_status & CALSTAT_APPLY) ? part_gamma(attached, f) : raw_reading(attached, f);
    if (glitch && sweep_points > 50 && (i == 23 || i == 117)) g = -g;   // one-point spikes, as at a generator mode change
    measured[0][i][0] = creal(g); measured[0][i][1] = cimag(g);
  }
}
static void cal_collect(int type) {
  if (cal_frequency0 != frequency0 || cal_frequency1 != frequency1 || cal_sweep_points != sweep_points) {
    cal_status = 0; cal_frequency0 = frequency0; cal_frequency1 = frequency1; cal_sweep_points = sweep_points;
  }
  for (int i = 0; i < sweep_points; i++) {
    double complex g = raw_reading(attached, getFrequency(i));
    cal_data[type][i][0] = creal(g); cal_data[type][i][1] = cimag(g);
  }
  sim_now += 800;
}
static void cal_done(void) { cal_status |= CALSTAT_APPLY; }
static void dt_sweep_now(freq_t lo, freq_t hi, uint16_t points) {
  set_sweep_points(points); set_sweep_frequency(ST_START, lo); set_sweep_frequency(ST_STOP, hi); sim_sweep();
}

// Scripted input
static uint16_t q_btn, q_release; static int q_touch_x = -1, q_touch_y = -1, q_touch_phase;
// Jog held: get_buttons reports the direction until sim_now passes hold_until
static systime_t hold_until; static int hold_mask;
static int get_buttons(void) { return sim_now < hold_until ? hold_mask : 0; }
static systime_t last_button_down_ticks;
static uint16_t btn_check(void) { uint16_t v = q_btn; q_btn = 0; return v; }
static uint16_t btn_wait_release(void) { return q_release; }
// As the panel reports a tap: PRESSED once, DOWN while the finger stays, RELEASED once, then NONE
static int sim_console_waiting;                     // a console command is queued for the sweep thread
static bool dt_console_waiting(void) { return sim_console_waiting != 0; }
static int sim_touch_stuck;                          // a touch sent over USB: it stays down until `release`
static int touch_check(void) {
  if (q_touch_phase == 0) return EVT_TOUCH_NONE;
  if (q_touch_phase == 1) { q_touch_phase = 2; return EVT_TOUCH_PRESSED; }
  if (sim_touch_stuck)    return EVT_TOUCH_DOWN;
  if (q_touch_phase < 5)  { q_touch_phase++; return EVT_TOUCH_DOWN; }
  q_touch_phase = 0; return EVT_TOUCH_RELEASED;
}
static int sim_finger_down(void) { return q_touch_phase != 0; }
static void touch_position(int *x, int *y) { *x = q_touch_x; *y = q_touch_y; }

// Saved-results flash page: starts full of leftovers from an old calibration slot
#define DT_RESULTS_SIZE 0x800
static uint16_t fake_flash[DT_RESULTS_SIZE / 2];
static int flash_writes;
static void sim_flash_write(const void *buf) { memcpy(fake_flash, buf, DT_RESULTS_SIZE); flash_writes++; }
#define main dt_unused_main

// Stock LCD functions as used by Lite: fills, 6x10 text (scaled), lines
typedef uint16_t pixel_t;
#define RGB565(r,g,b)  ( (((g)&0x1c)<<11) | (((b)&0xf8)<<5) | ((r)&0xf8) | (((g)&0xe0)>>5) )
static pixel_t foreground_color, background_color;
#include "lite_font6x10.h"
#define FONT_START_CHAR   0x16
#define FONT_GET_HEIGHT     10
#define FONT_GET_DATA(ch)   (&x6x10_bits[(ch-FONT_START_CHAR)*FONT_GET_HEIGHT])
#define FONT_GET_WIDTH(ch)  (8-(x6x10_bits[(ch-FONT_START_CHAR)*FONT_GET_HEIGHT]&0x7))
static int lite_overflow;
static void px(int x, int y, pixel_t c) {
  if (x < 0 || y < 0 || x >= LCD_HEIGHT || y >= LCD_WIDTH) { lite_overflow++; return; }
  uint16_t v = (uint16_t)((c >> 8) | (c << 8));
  fb[y][x][0] = ((v >> 11) & 31) * 255 / 31; fb[y][x][1] = ((v >> 5) & 63) * 255 / 63; fb[y][x][2] = (v & 31) * 255 / 31;
}
static int big_fills;   // clears of a large area: what makes the H's screen blink
static void lcd_fill(int x, int y, int w, int h) { if (w * h > 20000) big_fills++; for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) px(x + c, y + r, background_color); }
static int lcd_drawchar_size(uint8_t ch, int x, int y, int size) {
  const uint8_t *b = FONT_GET_DATA(ch); int w = FONT_GET_WIDTH(ch);
  for (int r = 0; r < FONT_GET_HEIGHT; r++) for (int c = 0; c < w; c++)
    for (int i = 0; i < size; i++) for (int j = 0; j < size; j++)
      px(x + c * size + j, y + r * size + i, (b[r] << c) & 0x80 ? foreground_color : background_color);
  return w * size;
}
static void lcd_drawstring(int x, int y, const char *s) { while (*s) x += lcd_drawchar_size((uint8_t)*s++, x, y, 1); }
static int lcd_drawstring_size(const char *s, int x, int y, int size) { while (*s) x += lcd_drawchar_size((uint8_t)*s++, x, y, size); return x; }
static void lcd_line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) { px(x0, y0, foreground_color); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
#define plot_printf snprintf
#define DT_LITE_VERSION "Lite 0.9"
void dt_enter(void);
void dt_at_freq(freq_t f, float *s, float *r, float *x);
#define main dt_unused_main
#include "../../vna_modules/dt_analyzer.c"
#define __DFU_SOFTWARE_MODE__
static int dfu_entered;
static void ui_enter_dfu(void) { dfu_entered++; }
#include "../../vna_modules/dt_fonts.c"
static long l_decoded;            // pixels l_text decoded (see L_COUNT in dtl_ui.c)
#define L_COUNT(n) (l_decoded += (n))
static const char *sim_keys[4];   // the soft key labels as last drawn (see L_KEYS_HOOK in dtl_ui.c)
#define L_KEYS_HOOK(k) memcpy(sim_keys, (k), sizeof sim_keys)
#include "../../vna_modules/dtl_ui.c"
#undef main

//------------------------------------------------------------------------------
// Test driver
//------------------------------------------------------------------------------
static int fails, shot_n;
static void loop_once(void) { sim_sweep(); dt_sweep_fresh = true; dt_ui_draw(REDRAW_PLOT); sim_now += 300; }   // main.c: sweep, then draw
static void shot(const char *name) {
  char path[256]; snprintf(path, sizeof path, "out_lite/%02d_%s.ppm", ++shot_n, name);
  FILE *f = fopen(path, "wb"); fprintf(f, "P6 240 320 255\n"); fwrite(fb, 1, sizeof fb, f); fclose(f);
  { char gn[64]; snprintf(gn, sizeof gn, "%02d_%s", shot_n, name); golden_add(gn, fb, sizeof fb); }
}
static void expect(const char *what, int ok) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }
static void act(void) { operation_requested |= OP_LEVER; dt_ui_input(); loop_once(); }
static void push(void)      { q_btn = EVT_BUTTON_SINGLE_CLICK; q_release = EVT_BUTTON_SINGLE_CLICK; act(); }
static void long_push(void) { q_btn = EVT_BUTTON_SINGLE_CLICK; q_release = EVT_BUTTON_DOWN_LONG; act(); }
static void jog(int d)      { q_btn = d > 0 ? EVT_UP : EVT_DOWN; act(); }
static void jog_hold(int d, int ms) { hold_mask = d > 0 ? BUTTON_UP : BUTTON_DOWN; hold_until = sim_now + ms; jog(d); hold_until = 0; }
static void tap(int x, int y) { q_touch_x = y; q_touch_y = LCD_HEIGHT - 1 - x; /* portrait -> landscape panel */ q_touch_phase = 1; operation_requested |= OP_TOUCH; dt_ui_input(); loop_once(); }
// Press the soft key with this label (by name, so a test still presses the same key when the layout changes)
static void keyl(const char *label) {
  if (L.dirty || L.live) l_render();               // as the unit would have drawn it by now
  for (int i = 0; i < 4; i++) if (sim_keys[i] && !strcmp(sim_keys[i], label)) { tap(((i + 3) & 3) * 60 + 30, 300); return; }   // the way out is drawn at the right
  printf("  FAIL no key \"%s\" on view %d\n", label, L.view); fails++;
}
#define SX(e) ((e) - LM_GEN)   // a Settings entry's row in the Settings list
static uint8_t fb_live[320][240][3];
// A sweep redraws in place: no large clear, and the result must be exactly what
// a full redraw draws (nothing of the old values left behind)
static void live_check(const char *name) {
  char m[96];
  big_fills = 0; loop_once();
  snprintf(m, sizeof m, "%s: sweep redraw has no full-screen clear", name); expect(m, big_fills == 0);
  memcpy(fb_live, fb, sizeof fb); L.dirty = true; l_render();
  snprintf(m, sizeof m, "%s: sweep redraw matches a full redraw", name); expect(m, memcmp(fb_live, fb, sizeof fb) == 0);
}
static void screen(const char *name) { lite_overflow = 0; L.dirty = true; l_render(); shot(name); expect(name, lite_overflow == 0); }


// l_text decodes each character pixel about once, however many strips the
// string takes (the old method decoded every character from its top in every strip)
static void text_cost(const char *str, int size) {
  const dt_font_t *f = l_font(size, str);
  l_box_t bx = l_font_box(f);
  int w = l_width_f(f, str);
  if (w > L_W) w = L_W;
  long area = 0, old = 0, n = 0;
  int rows = SPI_BUFFER_SIZE / w;
  for (const char *p = str; *p; p++) { const dt_glyph_t *g = l_glyph(f, (uint8_t)*p); if (g) { area += g->w * g->h; n++; } }
  for (int r0 = 0; r0 < bx.h; r0 += rows) {
    int rh = bx.h - r0 < rows ? bx.h - r0 : rows;
    for (const char *p = str; *p; p++) {
      const dt_glyph_t *g = l_glyph(f, (uint8_t)*p);
      if (!g || !g->w) continue;
      int gr0 = bx.top + r0 - g->yo, gr1 = gr0 + rh;
      if (gr0 < 0) gr0 = 0;
      if (gr1 > g->h) gr1 = g->h;
      if (gr0 < gr1) old += gr1 * g->w;
    }
  }
  l_decoded = 0;
  l_text(0, 100, 0, size, C_TEXT, C_BG, str);
  int strips = (bx.h + rows - 1) / rows;
  char m[128];
  snprintf(m, sizeof m, "\"%s\" size %d: %ld pixels decoded for %ld (was %ld, %d strips)", str, size, l_decoded, area, old, strips);
  expect(m, l_decoded <= area + 16 * n * strips && (strips < 2 || l_decoded < old));
}

int main(int argc, char **argv) {
  printf("DipStick Lite simulator\n");
  expect("text at the right screen edge returns without drawing",
         l_text(L_W, 0, 0, 1, C_TEXT, C_BG, "X") == 0);
  dt_ui_start(); loop_once();
  expect("starts on the menu with no calibration", L.view == LV_MENU);
  screen("menu");
  printf("1. Calibrate HF ALL\n");
  L.sel = LM_CAL; push(); screen("cal_setup");
  push(); expect("calibration started", L.view == LV_CAL_STEP && L.cal_step == 0); screen("cal_open");
  // The OPEN step is not judged alone (no fixed number tells an OPEN from a LOAD on every unit,
  // issue #45): a LOAD fitted there is caught at the SHORT step, which sends you back to OPEN.
  attached = PART_LOAD; push(); expect("a LOAD at the OPEN step: no warning yet, on to SHORT", L.cal_warn == 0 && L.cal_step == 1);
  attached = PART_SHORT; keyl("MEASURE"); expect("the SHORT step shows the OPEN step read a LOAD", L.cal_warn == 4 && L.cal_step == 1); screen("cal_redo_open");
  keyl("REDO"); expect("REDO goes back to the OPEN step", L.cal_step == 0 && L.cal_warn == 0);
  attached = PART_OPEN; keyl("MEASURE"); expect("OPEN measured, on to SHORT", L.cal_step == 1 && L.cal_warn == 0);
  attached = PART_LOAD; keyl("MEASURE"); expect("a LOAD at the SHORT step is caught", L.cal_warn == 3 && L.cal_step == 1); screen("cal_wrong_part");
  attached = PART_OPEN; keyl("MEASURE"); expect("an OPEN at the SHORT step is caught", L.cal_warn == 1 && L.cal_step == 1);
  attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
  expect("calibrated and saved", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[0]); screen("cal_done");
  printf("1a2. The same part twice, then IGNORE: no calibration may be saved from it\n");
  { bool keep = slot_used[0]; properties_t ks = slots[0];
    slot_used[0] = false;
    long_push(); L.sel = LM_CAL; push(); push();
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_OPEN; keyl("MEASURE");
    expect("OPEN again on the SHORT step is caught", L.cal_warn == 1 && L.cal_step == 1);
    keyl("IGNORE"); expect("IGNORE goes on to the LOAD step", L.cal_step == 2 && !L.cal_warn);
    attached = PART_LOAD; keyl("MEASURE");
    expect("the LOAD step refuses it: OPEN and SHORT read alike", L.view == LV_CAL_STEP && L.cal_warn == 5 && !slot_used[0]);
    keyl("REDO"); expect("REDO starts again from the OPEN step", L.cal_step == 0 && !L.cal_warn);
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("then a correct calibration saves", L.view == LV_CAL_DONE && slot_used[0]);
    slots[0] = ks; slot_used[0] = keep; }
  printf("1b. A unit with a small raw signal (issue #45): the right parts give no warning\n");
  {
    bool keep = slot_used[0];
    raw_scale = 0.094;
    long_push(); L.sel = LM_CAL; push(); push();
    expect("calibration started", L.view == LV_CAL_STEP && L.cal_step == 0);
    attached = PART_OPEN; keyl("MEASURE"); expect("OPEN: no warning", L.cal_warn == 0 && L.cal_step == 1);
    attached = PART_SHORT; keyl("MEASURE"); expect("SHORT: no warning", L.cal_warn == 0 && L.cal_step == 2);
    attached = PART_LOAD; keyl("MEASURE"); expect("LOAD: no warning, calibrated and saved", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[0]);
    long_push(); L.sel = LM_CAL; push(); push();
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("a LOAD at the SHORT step is still caught on this unit", L.cal_warn == 3 && L.cal_step == 1);
    attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("calibrated again", L.view == LV_CAL_DONE && !L.cal_bad);
    raw_scale = 1.0;
    long_push(); L.sel = LM_CAL; push(); push();
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("back on a normal unit: calibrated and saved", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[0]);
    (void)keep;
  }
  printf("1c. The wrong-part check against readings recorded from a real 2.8\" H, all three ranges\n");
  bool keep1 = slot_used[1], keep2 = slot_used[2];   // the tests after this expect only what was calibrated before it
  real_h = 1;
  for (int r = 0; r < 3; r++) {
    static const char *const rn[3] = {"HF ALL", "VHF/UHF", "LoRa"};
    char t[96];
    for (int worse = 0; worse < 2; worse++) {
      load_scale = worse ? 1.6 : 1.0;                // a unit whose LOAD reads 60% larger (one such H: issue #45)
#define CALSTART() do { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); L.sel = LM_CAL; push(); L.sel = r; push(); } while (0)
#define T(x) (snprintf(t, sizeof t, "%s%s: %s", rn[r], worse ? " (worse unit)" : "", x), t)
      CALSTART(); expect(T("started on the range"), L.view == LV_CAL_STEP && L.cal_step == 0 && L.cal_range == r);
      attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE");
      expect(T("OPEN then SHORT accepted"), L.cal_step == 2 && !L.cal_warn);
      attached = PART_LOAD; keyl("MEASURE"); expect(T("LOAD accepted, calibration done"), L.view == LV_CAL_DONE);
      CALSTART(); attached = PART_LOAD; keyl("MEASURE"); expect(T("LOAD at the OPEN step passes for now"), L.cal_step == 1 && !L.cal_warn);
      attached = PART_SHORT; keyl("MEASURE");
      if (L.cal_warn == 4) expect(T("...and is caught at the SHORT step"), 1);
      else {                                         // not clear yet on this range: the LOAD step settles it
        expect(T("...SHORT step says nothing where it is not clear"), L.cal_step == 2 && !L.cal_warn);
        attached = PART_LOAD; keyl("MEASURE"); expect(T("...and is caught at the LOAD step"), L.cal_step == 2 && L.cal_warn == 4);
        keyl("REDO"); expect(T("...REDO goes back to OPEN"), L.cal_step == 0 && !L.cal_warn);
      }
      CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
      expect(T("LOAD at the SHORT step caught"), L.cal_warn == 3);
      CALSTART(); attached = PART_OPEN; keyl("MEASURE"); keyl("MEASURE"); expect(T("OPEN left on at the SHORT step caught"), L.cal_warn == 1);
      CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); keyl("MEASURE");
      expect(T("SHORT left on at the LOAD step caught"), L.cal_warn == 2);
      attached = PART_OPEN; keyl("MEASURE"); expect(T("OPEN at the LOAD step caught"), L.cal_warn == 1);
#undef T
#undef CALSTART
    }
  }
  printf("1d. A weak unit near 1 GHz (issue #72): a correct kit calibrates, wrong parts are still caught\n");
  real_h = 2; load_scale = 1.0;
#define CALSTART() do { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); L.sel = LM_CAL; push(); L.sel = 2; push(); } while (0)
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE");
  expect("weak unit: OPEN then SHORT accepted", L.cal_step == 2 && !L.cal_warn);
  attached = PART_LOAD; keyl("MEASURE"); expect("weak unit: LOAD accepted, calibration done", L.view == LV_CAL_DONE);
  CALSTART(); attached = PART_LOAD; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE");
  expect("weak unit: LOAD at the OPEN step caught at the SHORT step", L.cal_warn == 4);
  keyl("IGNORE"); expect("...and that warning can be ignored", L.cal_step == 2 && !L.cal_warn);
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
  expect("weak unit: LOAD at the SHORT step caught", L.cal_warn == 3);
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); keyl("MEASURE"); expect("weak unit: OPEN left on at the SHORT step caught", L.cal_warn == 1);
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); keyl("MEASURE");
  expect("weak unit: SHORT left on at the LOAD step caught", L.cal_warn == 2);
  attached = PART_OPEN; keyl("MEASURE"); expect("weak unit: OPEN at the LOAD step caught, as OPEN and LOAD alike", L.cal_step == 2 && L.cal_warn == 4);
  keyl("IGNORE"); expect("...IGNORE finishes the calibration all the same", L.view == LV_CAL_DONE);
#undef CALSTART
  real_h = 0; load_scale = 1.0;
  for (int r = 2; r >= 0; r--) { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); L.sel = LM_CAL; push(); L.sel = r; push(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE"); }
  slot_used[1] = keep1; slot_used[2] = keep2;
  for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();

  printf("2. Antenna Check on 20m\n");
  attached = PART_ANTENNA; res[0].fr = 14.05e6; res[0].rr = 55; res[0].q = 12;
  L.view = LV_BANDS; L.sel = 5; push();
  loop_once(); loop_once();
  expect("20m open", L.view == LV_CHECK && dt_band == 5 && L.have);
  // One firmware pass: the 20m sweep completes, the band steps up in ui_process(), and draw_all()
  // runs before any 17m sweep (main.c: sweep, ui_process, draw_all)
  dt_sweep_fresh = true; l_band_step(1); dt_ui_draw(REDRAW_PLOT);
  expect("17m shows no result from the 20m sweep", dt_band == 6 && !L.have);
  loop_once(); expect("17m's own sweep is analysed", L.have);
  l_band_step(-1); loop_once(); loop_once(); expect("back on 20m", dt_band == 5 && L.have);
  screen("check_20m");
  res[0].fr = 14.19e6; live_check("check"); screen("check_on_target");
  res[0].fr = 13.70e6; live_check("check, dip below band");
  res[0].fr = 14.25e6; res[0].rr = 90; live_check("check, higher SWR"); res[0].rr = 55;
  attached = PART_NOTHING; loop_once(); screen("check_no_load");
  attached = PART_LOAD; loop_once(); screen("check_dummy_load");
  attached = PART_ANTENNA;
  printf("2a. MODE under TARGET\n");
  expect("MODE starts as BAND, target mid-band", dt_mode == DT_MODE_BAND && dt_target_freq == 14175000);
  push(); expect("jog push -> CW, stays in Antenna Check", L.view == LV_CHECK && dt_mode == DT_MODE_CW && dt_target_freq == 14035000);
  screen("check_mode_cw");
  tap(120, 137); expect("tap MODE -> DIGITAL", dt_mode == DT_MODE_DIGI);
  push(); expect("push -> SSB", dt_mode == DT_MODE_SSB && dt_target_freq == 14250000);
  push(); expect("push -> AM", dt_mode == DT_MODE_AM);
  push(); expect("20m has no FM: wraps to BAND", dt_mode == DT_MODE_BAND && dt_target_freq == 14175000);
  printf("3. SWR chart\n");
  long_push(); L.sel = LM_CHART; push(); loop_once();
  expect("chart open", L.view == LV_CHART); for (int i = 0; i < 5; i++) jog(1); res[0].fr = 14.10e6; live_check("chart"); screen("chart");
#ifdef DT_LITE_SMITH
  printf("3s. Smith chart (experimental build)\n");
  long_push(); L.sel = LM_SMITH; push(); loop_once();
  expect("Smith chart open", L.view == LV_SMITH && L.have);
  for (int i = 0; i < 20; i++) jog(1);
  loop_once(); screen("smith");
  { int m = L.marker; jog(1); expect("jog moves the marker", L.marker > m); }
  keyl("BAND+"); loop_once(); expect("BAND+ stays on the Smith chart", L.view == LV_SMITH && dt_band == 6);
  keyl("BAND-"); loop_once(); expect("BAND- back to 20m", L.view == LV_SMITH && dt_band == 5);
  // After a sweep only the trace is redrawn (a full clear every sweep flickered on the device)
  res[0].fr = 14.25e6; live_check("smith, antenna moved");
  res[0].rr = 80; live_check("smith, antenna changed");
  attached = PART_OPEN; loop_once(); live_check("smith, open");
  attached = PART_SHORT; loop_once(); live_check("smith, short");
  attached = PART_ANTENNA; res[0].rr = 50; res[0].fr = 14.10e6; loop_once(); live_check("smith, antenna back");
  jog(1); live_check("smith, marker moved");
  // A reading that only shakes (a pixel or two) must not redraw the trace at all
  { memcpy(fb_live, fb, sizeof fb); res[0].rr = 50.6; loop_once(); res[0].rr = 49.5; loop_once();
    expect("smith: a steady trace is left alone", memcmp(fb_live[70], fb[70], sizeof fb[0] * 192) == 0);
    res[0].rr = 50; loop_once(); }
  attached = PART_LOAD; loop_once(); loop_once(); screen("smith_load");
  attached = PART_OPEN; loop_once(); loop_once(); screen("smith_open");
  attached = PART_ANTENNA; loop_once();
  keyl("MENU"); expect("MENU goes back to the menu on Smith Chart", L.view == LV_MENU && L.sel == LM_SMITH);
#endif
  printf("3b. HF Overview (an EFHW for 40/20/15/10 m)\n");
  {
    typeof(res[0]) keep = res[0];
    // An end-fed half-wave through its transformer: near 50 ohm on the fundamental
    // and each harmonic, the harmonics a little high, as real ones run
    res[0].fr = 7.10e6; res[0].rr = 52; res[0].q = 14;
    res[1].fr = 14.25e6; res[1].rr = 58; res[1].q = 16;
    res[2].fr = 21.45e6; res[2].rr = 64; res[2].q = 18;
    res[3].fr = 28.70e6; res[3].rr = 72; res[3].q = 20;
    n_res = 4;
    long_push(); L.sel = LM_HF;
    { bool u = slot_used[0]; slot_used[0] = false; push();
      expect("no HF calibration: says so, sweep left alone", L.view == LV_HF && !L.hf_ok); screen("hf_no_cal");
      keyl("CAL"); expect("CAL goes to Calibrate", L.view == LV_CAL_SETUP); slot_used[0] = u; }
    long_push(); L.sel = LM_HF; push(); loop_once();
    expect("HF Overview sweeps 1.5-31 MHz", L.view == LV_HF && L.hf_ok && frequency0 == 1500000 && frequency1 == 31000000 && L.have);
    // As on the device: opened with no sweep yet, then only sweep redraws. The band
    // names in the table must still be there (they were drawn on a full redraw only)
    { int ink = 0; for (int y = 198; y < 276; y++) for (int x = 8; x < 48; x++) if (fb[y][x][0] > 100) ink++;
      expect("band names in the table after the first sweeps", ink > 200); }
    printf("   best SWR:");
    for (int k = 0; k < L_HF_BANDS; k++) printf(" %s %.2f", dt_bands[k].name, l_hf_best(k));
    printf("\n");
    expect("40m good", l_hf_best(3) < 1.5f);
    expect("20m and 15m under 2", l_hf_best(5) < 2.0f && l_hf_best(7) < 2.0f);
    expect("10m under 2.5", l_hf_best(9) < 2.5f);
    expect("30m and 17m high (no harmonic there)", l_hf_best(4) > 3.0f && l_hf_best(6) > 3.0f);
    { int nan = 0; for (int k = 0; k < L_HF_BANDS; k++) if (l_hf_best(k) != l_hf_best(k)) nan++;
      expect("no band reads NaN (160m and 80m are off the scale here)", nan == 0 && l_hf_best(0) > 10.0f && l_hf_best(1) > 10.0f); }
    screen("hf_overview");
    live_check("hf overview");
    // Marker: jog, and a tap on the chart (not on the band table)
    { int m = L.marker; jog(1); expect("jog moves the marker", L.marker == m + 2); }
    { int m = L.marker; tap(120, 240); expect("a tap on the band table leaves the marker", L.marker == m); }
    tap(L_CHART_X + (int)((21.3e6 - 1.5e6) / 29.5e6 * (L_CHART_W - 1)), 100);
    expect("a tap on the chart moves the marker to 15m", l_hf_band_at(getFrequency(L.marker)) == 7);
    screen("hf_marker_15m");
    keyl("CHECK"); loop_once();
    expect("CHECK opens Antenna Check on 15m", L.view == LV_CHECK && dt_band == 7 && frequency0 < 21000000 && frequency1 > 21450000);
    screen("hf_zoom_15m");
    // Back out of HF Overview restores the band's own sweep
    long_push(); L.sel = LM_HF; push(); loop_once();
    long_push(); expect("leaving restores the band sweep", L.view == LV_MENU && L.sel == LM_HF && frequency1 < 31000000 && dt_band == 7);
    n_res = 1; res[0] = keep;
    l_open_band(5);
  }
  printf("4. Tune Mode\n");
  long_push(); L.sel = LM_TUNE; push(); loop_once(); loop_once();
  expect("tune open", L.view == LV_TUNE && L.tune_f > 14000000 && L.tune_f < 14400000); live_check("tune");
  jog(1); live_check("tune after a step"); screen("tune");
  printf("4b. Jog held: keeps going\n");
  {
    long_push(); l_go(LV_BANDS, 0);           // a list longer than the menu, now that it is short (issue #97)
    jog_hold(1, 300); expect("held 0.3 s: one step", L.sel == 1);
    jog_hold(1, 1400); printf("     band list held 1.4 s: %d rows\n", L.sel - 1);
    expect("band list held 1.4 s: about 9 rows, one at a time", L.sel - 1 >= 6 && L.sel - 1 <= 11);
    jog(-1); expect("a plain jog still works after a hold", L.sel >= 6 && L.sel <= 11);
    long_push(); L.sel = LM_CHART; push(); loop_once();
    { int m = L.marker; jog_hold(-1, 1400); printf("     chart marker held 1.4 s: %d points\n", m - L.marker);
      expect("SWR Chart marker keeps moving when held", m - L.marker >= 12); }
    long_push(); L.sel = LM_TUNE; push(); loop_once();
    { freq_t f0 = L.tune_f; jog_hold(1, 5000); int n = (int)((L.tune_f - f0) / l_tune_steps[L.tune_step]);
      printf("     Tune held 5 s: %d steps\n", n);
      expect("held 5 s in Tune: speeds up (more than 50 steps)", n > 50); }
    long_push(); L.sel = LM_CHECK; push(); loop_once();
    { int b = dt_band, sv = config_saves; jog_hold(1, 2000);
      expect("Antenna Check band: no repeat (each band is saved)", dt_band == (b + 1) % DT_BAND_COUNT && config_saves <= sv + 1); }
    long_push(); L.sel = LM_CABLE; push();
    { int c = L_CFG_COAX, sv = config_saves;
      jog_hold(1, 2000);
      expect("Cable Check coax: no repeat", L_CFG_COAX == (c + 1) % L_COAX_COUNT);
      jog(-1); long_push();
      expect("returning to the original coax needs no write", config_saves == sv);
      push(); keyl("COAX"); jog(1); jog(-1);
      expect("coax steps do not write flash", config_saves == sv);
      long_push();
      expect("leaving saves the final coax choice once", config_saves == sv + 1 && L_CFG_COAX == (c + 1) % L_COAX_COUNT);
      push();
    }
    l_open_band(5);
  }
  printf("5. Cable Check\n");
  long_push(); L.sel = LM_CABLE; push(); screen("cable_start");
  attached = PART_CABLE; cab_len = 15.39; cab_vf = 0.66; cab_k = 0.173; cab_end = 1;
  int cable_saves = config_saves;
  while (L_CFG_COAX != 0) jog(1);
  expect("no write before MEASURE", config_saves == cable_saves);
  keyl("MEASURE"); expect("50 ft RG-58 open", (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & DT_CABLE_SHORT)); screen("cable_open");
  cab_end = -1; keyl("MEASURE"); expect("shorted far end", L.cab.flags & DT_CABLE_SHORT); screen("cable_short");
  expect("two measurements save a changed coax choice once", config_saves == cable_saves + 1);
  { int sv = config_saves;
    keyl("COAX"); keyl((L_CFG_FLAGS & L_FLAG_METRES) ? "FT" : "M"); keyl("MENU");
    expect("unit change saves the coax too, with no extra write on exit", config_saves == sv + 1);
    push(); jog(-1); keyl((L_CFG_FLAGS & L_FLAG_METRES) ? "FT" : "M");
  }
  printf("5b. Coax Test\n");
  long_push(); L.sel = LM_COAX; push(); screen("coax_length");
  L_CFG_FLAGS &= (uint8_t)~L_FLAG_METRES;            // feet
  L.cx_lstep = 2; for (int i = 0; i < 5; i++) jog(1); L.cx_lstep = 0; jog(1); jog(-1);
  expect("length entered: 50.0 ft", L.cx_len10 == 500);
  live_check("coax length");
  screen("coax_length_set");
  keyl("MENU"); expect("MENU on the length step goes back to the menu", L.view == LV_MENU && L.sel == LM_COAX);
  push(); expect("back in Coax Test, length kept", L.view == LV_COAX && L.cx_len10 == 500);
  { int was = L.cx_lstep; tap(120, 120); expect("tapping STEP changes the step", L.cx_lstep == (was + 1) % 3); }
  keyl("NEXT"); expect("on to the open step", L.cx_step == 1); screen("coax_open");
  attached = PART_CABLE; cab_len = 15.24; cab_vf = 0.66; cab_k = 0.173; cab_z0 = 50; cab_end = -1;
  keyl("MEASURE"); expect("open step refuses a shorted far end", L.cx_step == 1 && L.cx_err == L_CX_SHORTED); screen("coax_open_shorted");
  cab_end = 1; keyl("MEASURE"); expect("open measured", L.cx_step == 2 && !L.cx_err);
  keyl("MEASURE"); expect("short step warns when the far end is still open", L.cx_step == 2 && L.cx_err == L_CX_NOSHORT); screen("coax_not_shorted");
  cab_end = -1; keyl("MEASURE"); expect("results", L.cx_step == 3);
  printf("   Z0 %.2f ohm (50), VF %.3f (0.66)\n", L.cx_z0, 2 * l_cx_len_m() / (299792458.0 * L.cx.delay));
  expect("Z0 within 3% of 50", fabsf(L.cx_z0 - 50) < 1.5f);
  expect("VF within 0.02 of 0.66", fabsf(2 * l_cx_len_m() / (299792458.0f * L.cx.delay) - 0.66f) < 0.02f);
  screen("coax_result");
  // A 75 ohm cable, 20 m of RG-6 (VF 0.85), no length given
  keyl("AGAIN"); L.cx_len10 = 0; keyl("NEXT");
  cab_len = 20; cab_vf = 0.85; cab_k = 0.12; cab_z0 = 75; cab_end = 1; keyl("MEASURE");
  cab_end = -1; keyl("MEASURE");
  printf("   75 ohm: Z0 %.2f\n", L.cx_z0);
  expect("Z0 within 3% of 75", fabsf(L.cx_z0 - 75) < 2.25f);
  screen("coax_result_75");
  // A short jumper: 1 m of 50 ohm (the VHF/UHF sweep does it)
  keyl("AGAIN"); L.cx_len10 = 33; keyl("NEXT");
  cab_len = 1.0; cab_vf = 0.66; cab_k = 0.173; cab_z0 = 50; cab_end = 1; keyl("MEASURE");
  cab_end = -1; keyl("MEASURE");
  printf("   1 m jumper: Z0 %.2f, VF %.3f\n", L.cx_z0, 2 * l_cx_len_m() / (299792458.0 * L.cx.delay));
  expect("1 m jumper: Z0 within 5% of 50", fabsf(L.cx_z0 - 50) < 2.5f);
  cab_z0 = 50; attached = PART_ANTENNA; keyl("MENU");
  printf("6. Menu, About, easter egg\n");
  { // UP/DOWN keys page through a list; the jog moves one row
    __typeof__(L) saved = L;
    l_go(LV_BANDS, 0); loop_once();
    int pages = (DT_BAND_COUNT + L_ROWS - 1) / L_ROWS;
    expect("the band list is longer than a page", DT_BAND_COUNT > L_ROWS);
    keyl("DOWN"); expect("DOWN: next page, its first row", L.sel == L_ROWS && L.top == L_ROWS && L.view == LV_BANDS);
    for (int i = 1; i < pages; i++) keyl("DOWN");
    expect("DOWN on the last page wraps to the first", L.sel == 0 && L.top == 0);
    keyl("UP"); expect("UP on the first page wraps to the last", L.top == (pages - 1) * L_ROWS && L.sel == L.top);
    jog(-1); expect("the jog still moves one row after paging", L.sel == (pages - 1) * L_ROWS - 1);
    L.sel = 0; L.top = 0; loop_once();
    for (int i = 0; i < L_ROWS + 2; i++) jog(1);
    loop_once(); expect("the jog scrolls the page part way", L.top > 0 && L.top < L_ROWS);
    keyl("UP"); expect("UP on a part-scrolled page goes to its start", L.top == 0 && L.sel == 0);
    long_push(); L.sel = LM_CAL; push(); expect("calibrate list open", L.view == LV_CAL_SETUP);
    keyl("DOWN"); expect("a list that fits on one page: DOWN still moves one row", L.sel == 1);
    keyl("UP"); expect("and UP one row", L.sel == 0);
    l_go(LV_BANDS, L_ROWS + 3); loop_once();
    expect("opening a list on a row: the page UP/DOWN would show", L.top == L_ROWS && L.sel == L_ROWS + 3);
    L = saved;
  }
  // issue #97: the settings live under Settings, as on the H4
  for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();
  expect("main menu: the screens, Calibrate, then Settings", l_list_len() == LM_MAIN_N && !strcmp(l_menu_label(LM_MAIN_N - 1), "Settings") && LM_MAIN_N <= L_ROWS + 1);
  L.sel = LM_SET; push(); expect("Settings opens its own list", L.view == LV_SETTINGS && L.sel == 0 && l_list_len() == LM_SET_N);
  expect("Settings lists Generator to About", !strcmp(l_set_label(0), "Generator") && !strcmp(l_set_label(LM_SET_N - 1), "About"));
  long_push(); expect("long push in Settings: the main menu, on Settings", L.view == LV_MENU && L.sel == LM_SET);
  push(); keyl("MENU"); expect("MENU key in Settings: the main menu, on Settings", L.view == LV_MENU && L.sel == LM_SET);
  push(); L.sel = SX(LM_GEN); screen("menu_gen");
  expect("portrait rotation set", rotation == L_ROT_PORTRAIT);
  for (int i = 0; i < 3; i++) jog(1); screen("menu_scrolled");
  L.sel = SX(LM_DFU); push(); expect("firmware update asks first", L.dfu_armed && !dfu_entered); screen("menu_dfu_armed");
  jog(1); jog(-1); push(); expect("moving away cancels the ask", L.dfu_armed && !dfu_entered);
  push(); expect("second press enters firmware mode", dfu_entered == 1);
  // issue #20: the stock USB / SERIAL connection flag, which DipStick had no way to change
  L.sel = SX(LM_LINK); { int sv = config_saves; screen("menu_link");
    expect("PC link shown as USB", !strcmp(l_menu_label(LM_LINK), "PC link") && !strcmp(l_menu_value(LM_LINK), "USB"));
    push(); expect("PC link -> serial port, console moved, saved", sim_serial == 1 && sim_console_resets == 1 && config_saves > sv && !strcmp(l_menu_value(LM_LINK), "serial port"));
    screen("menu_link_serial");
    push(); expect("PC link back to USB", sim_serial == 0 && !strcmp(l_menu_value(LM_LINK), "USB")); }
  // issue #19: touch calibration started by tapping its row must wait for that finger to lift
  L.sel = SX(LM_TOUCH); { int runs = touch_cal_runs, sv = config_saves; push();
    expect("touch calibration by the jog push runs, and is saved", touch_cal_runs == runs + 1 && rotation == L_ROT_PORTRAIT && config_saves == sv + 1);
    loop_once(); tap(120, L_BAR_H + (SX(LM_TOUCH) - L.top) * L_ROW_H + L_ROW_H / 2);
    expect("touch calibration by a tap starts only once the finger is up", L.view == LV_SETTINGS && L.sel == SX(LM_TOUCH) && touch_cal_runs == runs + 2 && touch_cal_finger_down == 0 && rotation == L_ROT_PORTRAIT);
    jog(-1); expect("the jog still works after it (nothing left waiting for a release)", L.sel == SX(LM_TOUCH) - 1); }
  printf("6a. A touch held over USB does not block a console command (issue #93)\n");
  { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();
    L.top = 0; L.sel = 0; L.dirty = true; loop_once();
    sim_touch_stuck = 1; sim_console_waiting = 1;  // `touch` held, and a command queued behind it for this thread
    tap(120, L_BAR_H + (LM_TUNE - L.top) * L_ROW_H + L_ROW_H / 2);   // would spin for ever if the wait ignored the command
    expect("the tap was handled, and the wait for it to lift ended for the command", L.view == LV_TUNE && sim_finger_down());
    operation_requested |= OP_TOUCH; dt_ui_input();
    expect("a touch that is still down does nothing more", L.view == LV_TUNE);
    sim_touch_stuck = 0; sim_console_waiting = 0;
    for (int g = 0; g < 6; g++) { operation_requested |= OP_TOUCH; dt_ui_input(); }
    expect("`release`: lifted, nothing else happened", L.view == LV_TUNE && !sim_finger_down());
    for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); }
  printf("6b. A panel that reads pressed for good does not freeze the screen (pull request 37)\n");
  { L.top = 0; L.sel = 0; L.dirty = true; loop_once();
    sim_touch_stuck = 1;                           // stuck panel, and no console command to end the wait
    tap(120, L_BAR_H + (LM_TUNE - L.top) * L_ROW_H + L_ROW_H / 2);   // would spin for ever without the time limit
    expect("the tap was handled, and the wait gave up", L.view == LV_TUNE && sim_finger_down());
    long_push(); expect("the jog still works with the panel stuck", L.view == LV_MENU);
    sim_touch_stuck = 0;
    for (int g = 0; g < 6; g++) { operation_requested |= OP_TOUCH; dt_ui_input(); }
    expect("freed: lifted, nothing else happened", L.view == LV_MENU && !sim_finger_down()); }
  L.sel = LM_SET; push(); L.sel = SX(LM_ABOUT); push(); for (int i = 0; i < 5; i++) tap(120, 160);
  expect("DUDE APPROVED after 5 taps", L.about_taps == 5); screen("about");
  keyl("BACK"); expect("BACK on About: Settings, on About", L.view == LV_SETTINGS && L.sel == SX(LM_ABOUT));
  for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();
  L.view = LV_BANDS; L.sel = 20; screen("bands");
  printf("6b. Power on: last band (default) or menu\n");
  {
    l_open_band(5); L.view = LV_MENU;
    expect("default is last band", !(L_CFG_BAND & L_BAND_PWR_MENU) && !strcmp(l_menu_value(LM_PWR), "last band"));
    dt_ui_start(); expect("power on with last band: Antenna Check on 20m", L.view == LV_CHECK && dt_band == 5);
    long_push(); L.sel = LM_SET; push(); L.sel = SX(LM_PWR); { int sv = config_saves; push();
      expect("Power on -> menu, saved", (L_CFG_BAND & L_BAND_PWR_MENU) && config_saves == sv + 1 && !strcmp(l_menu_value(LM_PWR), "menu")); }
    screen("menu_power_on");
    l_open_band(7); expect("saving another band keeps the setting", (L_CFG_BAND & L_BAND_PWR_MENU) && (L_CFG_BAND & 0x1F) == 8);
    { int r = dt_itu; l_itu_store(DT_ITU_R1); l_itu_store(DT_ITU_R3); l_itu_store(r);
      expect("changing ITU region keeps the setting", L_CFG_BAND & L_BAND_PWR_MENU); }
    dt_ui_start(); expect("power on with menu: the menu, last band still kept", L.view == LV_MENU && L.sel == LM_CHECK && dt_band == 7);
    push(); loop_once(); expect("Antenna Check from there opens the kept band", L.view == LV_CHECK && dt_band == 7);
    long_push(); L.sel = LM_SET; push(); L.sel = SX(LM_PWR); push(); expect("Power on back to last band", !(L_CFG_BAND & L_BAND_PWR_MENU));
    dt_ui_start(); expect("power on: Antenna Check again", L.view == LV_CHECK && dt_band == 7);
  }
  printf("7. Battery in the title bar\n");
  {
    // room in the bar at 100 %: title, band (or range) name and battery must not touch
    const dt_font_t *f = &dt_font_smallb;
    int tight = 0, bw = l_width_f(f, "100%");
    for (int b = 0; b < DT_BAND_COUNT; b++)
      if (24 + l_width_f(f, "ANTENNA CHECK") + 4 > L_W - 4 - bw - 6 - l_width_f(f, dt_bands[b].name)) { tight++; printf("   too long: %s\n", dt_bands[b].name); }
    for (int r = 0; r < L_CAL_PRESETS; r++)
      if (24 + l_width_f(f, "CALIBRATE") + 4 > L_W - 4 - bw - 6 - l_width_f(f, l_cal_ranges[r].name)) tight++;
    expect("title, band name and battery fit side by side", tight == 0);
    sim_vbat = 3950; L.view = LV_MENU; L.sel = LM_CHECK; screen("menu_battery");
    expect("3.95 V shows 83%", l_bat_pct == 83 && l_bat_w == bw);
    sim_vbat = 4200; screen("menu_battery_full"); expect("4.2 V (charging) shows 100%", l_bat_pct == 100);
    // Antenna Check on GMRS/FRS, the longest band name
    int gm = -1; for (int b = 0; b < DT_BAND_COUNT; b++) if (!strcmp(dt_bands[b].name, "GMRS/FRS")) gm = b;
    expect("GMRS/FRS band found", gm >= 0);
    l_open_band(gm); l_go(LV_CHECK, 0); loop_once(); loop_once(); screen("check_battery_gmrs");
    // it drops while a screen stays open: the next sweep redraws just the number
    sim_vbat = 3740; live_check("battery change"); expect("3.74 V shows 60%", l_bat_pct == 60);
    sim_vbat = 3260; live_check("battery low"); screen("check_battery_low");
    int red = 0; for (int y = 0; y < L_BAR_H; y++) for (int x = L_W - 4 - bw; x < L_W - 4; x++) if (fb[y][x][0] > 200 && fb[y][x][1] < 110) red++;
    expect("6% is shown white on red", l_bat_pct == 6 && red > 100);
    sim_vbat = 3000; screen("check_battery_empty"); expect("below 3.2 V shows 0%", l_bat_pct == 0);
    // a board that cannot measure the battery: nothing drawn, band name back at the edge
    sim_vbat = -1; screen("check_no_battery_reading");
    int ink = 0; for (int y = 0; y < L_BAR_H; y++) for (int x = L_W - 4; x < L_W; x++) if (fb[y][x][2] > 60 || fb[y][x][0] < 200) ink++;
    expect("no reading: no battery field", l_bat_pct == -1 && l_bat_w == 0 && ink == 0);
    sim_vbat = 3950;
  }
  printf("8. Text drawing cost\n");
  text_cost("12.34", 5); text_cost("HIGH", 4); text_cost("Antenna Check", 2); text_cost("Free and open source (GPL).", 1);
  printf("9. The strip between a list and the keys\n");
  {
    int y0 = L_BAR_H + L_ROWS * L_ROW_H;
    l_open_band(5); l_go(LV_CHECK, 0); loop_once(); loop_once();   // its SWR graph reaches into that strip
    long_push(); expect("back on the menu", L.view == LV_MENU);
    int ink = 0; for (int y = y0; y < L_KEYS_Y; y++) for (int x = 0; x < L_W; x++) if (fb[y][x][0] | fb[y][x][1] | fb[y][x][2]) ink++;
#ifdef DT_LITE_SMITH
    expect("under the list: only MORE BELOW (Settings is the ninth row on the Smith build, issue #118)", ink > 0 && LM_MAIN_N > L_ROWS);
    { L.sel = LM_MAIN_N - 1; L.dirty = true; l_render();
      expect("at the last row the list has scrolled and Settings is on screen", L.top == LM_MAIN_N - L_ROWS && L.sel == LM_SET);
      screen("menu_more_above"); L.sel = 0; L.top = 0; L.dirty = true; l_render(); }
#else
    expect("nothing left over from Antenna Check under the list", ink == 0 && LM_MAIN_N <= L_ROWS);
#endif
    screen("menu_strip_clear");
    L.sel = 0; L.top = 0; L.dirty = true; l_render();
    uint8_t fl = L_CFG_FLAGS, bd = L_CFG_BAND;
    tap(120, y0 + (L_KEYS_Y - y0) / 2);
    expect("a tap under the last row opens nothing (it was the hidden next row)", L.view == LV_MENU && L.sel == 0 && L_CFG_FLAGS == fl && L_CFG_BAND == bd);
    L.view = LV_BANDS; L.sel = 0; L.top = 0; L.dirty = true; l_render();
    tap(120, y0 + 4); expect("same on the band list", L.view == LV_BANDS && L.sel == 0);
    tap(120, y0 - 4); expect("the last row on screen still opens", L.view == LV_CHECK && dt_band == L_ROWS - 1);
  }
  printf("10. Stock screens (touch calibration, touch test, firmware update): landscape\n");
  L.dirty = false;
  dtl_ui_landscape(true);
  expect("turned to landscape", rotation == 0);
  dtl_ui_landscape(false);
  expect("back to portrait, full redraw asked", rotation == L_ROT_PORTRAIT && L.dirty);
  L.dirty = false;
  dtl_ui_redraw();
  expect("after the message box a full redraw is asked, still portrait", rotation == L_ROT_PORTRAIT && L.dirty);
  printf("10b. Number pad: type the TARGET in Antenna Check, or the frequency in Tune Mode (issue 68)\n");
  {
#define KP(str) do { for (const char *q = (str); *q; q++) for (int i = 0; i < 12; i++) if (l_kp_keys[i] == *q) \
      tap((i % 3) * (L_W / 3) + 40, L_KP_Y + (i / 3) * L_KP_ROW_H + 10); } while (0)
    l_open_band(5); dt_mode_apply(); l_go(LV_CHECK, 0); loop_once(); loop_once();
    freq_t centre = dt_target_freq;
    tap(120, 120); if (L.dirty || L.live) l_render();
    expect("tapping TARGET opens the number pad, with nothing typed", L.view == LV_KEYPAD && L.kp_target && !L.kp[0]);
    expect("keys: BACK, RESET, kHz, MHz", !strcmp(sim_keys[0], "BACK") && !strcmp(sim_keys[1], "RESET") && !strcmp(sim_keys[2], "kHz") && !strcmp(sim_keys[3], "MHz"));
    KP("14.2"); expect("typed 14.2", !strcmp(L.kp, "14.2"));
    KP("."); expect("a second point is ignored", !strcmp(L.kp, "14.2"));
    KP("5<"); expect("the arrow key takes the last digit back", !strcmp(L.kp, "14.2"));
    screen("keypad_target"); live_check("keypad_target");
    keyl("MHz"); expect("MHz: back in Antenna Check with the target at 14.200", L.view == LV_CHECK && dt_target_freq == 14200000);
    tap(120, 120); KP("14150"); keyl("kHz"); expect("kHz: 14150 kHz is 14.150 MHz", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(120, 120); KP("7.1"); keyl("MHz");
    expect("a frequency outside the sweep is refused, with a reason", L.view == LV_KEYPAD && L.kp_err && dt_target_freq == 14150000);
    screen("keypad_target_error");
    KP("<"); expect("typing again clears the reason", !L.kp_err);
    keyl("BACK"); expect("BACK leaves the target unchanged", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(120, 120); keyl("MHz"); expect("nothing typed, MHz: back unchanged", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(120, 120); long_push(); expect("a long push in the number pad goes back to Antenna Check", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(120, 120); KP("14.3"); push(); expect("jog push enters MHz", L.view == LV_CHECK && dt_target_freq == 14300000);
    tap(120, 120); KP("999999999"); KP("9"); expect("nine characters at most", strlen(L.kp) == 9);
    keyl("MHz"); expect("a number far too big is refused, not wrapped round", L.view == LV_KEYPAD && L.kp_err && dt_target_freq == 14300000);
    keyl("RESET"); expect("RESET: the target back to the mode's frequency", L.view == LV_CHECK && dt_target_freq == centre);
    tap(120, 140); expect("a tap on MODE still steps the mode", L.view == LV_CHECK);
    l_tune_open(); loop_once();
    freq_t before = L.tune_f;
    tap(120, 100); if (L.dirty || L.live) l_render();
    expect("Tune Mode: tapping FREQUENCY opens the number pad, with no RESET key", L.view == LV_KEYPAD && !L.kp_target && !sim_keys[1]);
    expect("...and Tune Mode keeps sweeping its one frequency", sweep_points == SWEEP_POINTS_MIN);
    screen("keypad_tune");
    keyl("BACK"); expect("BACK leaves the frequency unchanged", L.view == LV_TUNE && L.tune_f == before);
    tap(120, 100); KP("146.52"); keyl("MHz"); expect("146.52 MHz typed in Tune Mode", L.view == LV_TUNE && L.tune_f == 146520000);
    tap(120, 100); KP("7074"); keyl("kHz"); expect("7074 kHz typed in Tune Mode", L.view == LV_TUNE && L.tune_f == 7074000);
    tap(120, 100); KP("5"); keyl("kHz"); expect("5 kHz is refused as too low", L.view == LV_KEYPAD && L.kp_err && L.tune_f == 7074000);
    KP("<9000"); keyl("MHz"); expect("9000 MHz is refused as too high", L.view == LV_KEYPAD && L.kp_err && L.tune_f == 7074000);
    long_push(); expect("a long push goes back to Tune Mode", L.view == LV_TUNE && L.tune_f == 7074000);
    long_push(); expect("...and from there to the menu", L.view == LV_MENU);
#undef KP
  }
  printf("10c. Leaving a screen puts its press-twice states back\n");
  { l_go(LV_ABOUT, 0); loop_once();
    for (int i = 0; i < 5; i++) tap(120, 150);
    expect("five taps on About show the banner", L.about_taps == 5);
    long_push(); expect("...and leaving About clears it", L.view != LV_ABOUT && L.about_taps == 0);
    L.dfu_armed = 1; l_go(LV_CHECK, 0);
    expect("an armed Firmware row is disarmed by going to another screen", L.dfu_armed == 0);
    l_go(LV_MENU, 0); loop_once(); }
  printf("11. The way out is the first key on every screen: MENU goes to the main menu, BACK one step back (issue 100)\n");
  {
#define WAYOUT(what, setup, label, ok) do { setup; L.dirty = true; l_render(); \
      expect(what ": the first key is " label, sim_keys[0] && !strcmp(sim_keys[0], label)); \
      keyl(label); expect(what ": " label " leads to " #ok, (ok)); } while (0)
    l_open_band(5);
    l_go(LV_MENU, 0); L.dirty = true; l_render();
    expect("Main menu: nothing to leave, then UP, DOWN, OPEN", !sim_keys[0] && !strcmp(sim_keys[1], "UP") && !strcmp(sim_keys[2], "DOWN") && !strcmp(sim_keys[3], "OPEN"));
    tap(210, 300); expect("...and a tap where the way out would be (bottom right) does nothing", L.view == LV_MENU && L.sel == 0);
    WAYOUT("Antenna Check",          l_go(LV_CHECK, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_CHECK);
    WAYOUT("Band list",              l_go(LV_BANDS, 0),                                    "MENU", L.view == LV_MENU);
    WAYOUT("Tune Mode",              l_tune_open(),                                        "MENU", L.view == LV_MENU && L.sel == LM_TUNE);
    WAYOUT("SWR Chart",              l_go(LV_CHART, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_CHART);
    WAYOUT("HF Overview",            l_hf_open(),                                          "MENU", L.view == LV_MENU && L.sel == LM_HF);
    l_hf_open(); L.dirty = true; l_render(); expect("HF Overview: the key that opens the band in Antenna Check reads CHECK", sim_keys[3] && !strcmp(sim_keys[3], "CHECK"));
    WAYOUT("Cable Check",            l_go(LV_CABLE, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_CABLE);
    WAYOUT("Coax Test, length step", (L.cx_step = 0, l_go(LV_COAX, 0)),                    "MENU", L.view == LV_MENU && L.sel == LM_COAX);
    WAYOUT("Coax Test, open step",   (L.cx_step = 1, l_go(LV_COAX, 0)),                    "BACK", L.view == LV_COAX && L.cx_step == 0);
    WAYOUT("Coax Test, result",      (L.cx_step = 3, l_go(LV_COAX, 0)),                    "MENU", L.view == LV_MENU && L.sel == LM_COAX);
    WAYOUT("Calibrate",              l_go(LV_CAL_SETUP, 0),                                "MENU", L.view == LV_MENU && L.sel == LM_CAL);
    WAYOUT("Calibration step",       (L.cal_warn = 0, L.cal_step = 0, l_go(LV_CAL_STEP, 0)), "BACK", L.view == LV_CAL_SETUP);
    WAYOUT("Calibrated",             l_go(LV_CAL_DONE, 0),                                 "MENU", L.view == LV_MENU);
    WAYOUT("Settings",               l_go(LV_SETTINGS, 0),                                 "MENU", L.view == LV_MENU && L.sel == LM_SET);
    WAYOUT("About",                  l_go(LV_ABOUT, 0),                                    "BACK", L.view == LV_SETTINGS && L.sel == SX(LM_ABOUT));
    WAYOUT("Target number pad",      (l_go(LV_CHECK, 0), l_kp_open(1)),                    "BACK", L.view == LV_CHECK);
    WAYOUT("Tune number pad",        (l_tune_open(), l_kp_open(0)),                        "BACK", L.view == LV_TUNE);
    l_back();
#ifdef DT_LITE_SMITH
    WAYOUT("Smith Chart",            l_go(LV_SMITH, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_SMITH);
#endif
#undef WAYOUT
    L.cx_step = 0; l_go(LV_MENU, 0);
  }
  printf("12. ADS-B 978 and 1090 (from chevybowtie's pull request #104)\n");
  {
    expect("26 bands, ADS-B 978 and 1090 last", DT_BAND_COUNT == 26 && !strcmp(dt_bands[24].name, "ADS-B 978") && !strcmp(dt_bands[25].name, "ADS-B 1090"));
    slot_used[3] = false; attached = PART_ANTENNA;
    l_go(LV_MENU, 0); L.sel = LM_CAL; push(); jog(1); jog(1); jog(1);
    expect("ADS-B is the fourth range", L.view == LV_CAL_SETUP && L.sel == 3); screen("adsb_cal_setup");
    push(); expect("ADS-B cal sweeps 940-1120 MHz", frequency0 == 940000000U && frequency1 == 1120000000U);
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("saved to slot 3", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[3]);
    attached = PART_ANTENNA; l_open_band(25); l_go(LV_CHECK, 0); loop_once(); loop_once();
    expect("1090: calibrated, target 1090", dt_band == 25 && dt_band_cal_slot(25) == 3 && dt_target_freq == 1090000000U);
    screen("adsb_check_1090");
    expect("978 has a calibration too", dt_band_cal_slot(24) >= 0);
  }
  printf("13. Cable Check on a short cable (issue #113)\n");
  {
    for (int r = 0; r < 2; r++) if (!slot_used[r]) {           // HF and VHF/UHF calibrated
      l_go(LV_MENU, 0); L.sel = LM_CAL; push(); for (int i = 0; i < r; i++) jog(1); push();
      attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    }
    expect("HF and VHF/UHF are calibrated", dt_cal_slot_for(3000000, 28000000) >= 0 && dt_cal_slot_for(50000000, 200000000) >= 0);
    l_go(LV_MENU, 0); L.sel = LM_CABLE; push();
    attached = PART_CABLE; cab_len = 0.61; cab_vf = 0.66; cab_k = 0.173; cab_end = 1;
    keyl("MEASURE");
    float len = 299792458.0f * 0.66f * L.cab.delay / 2;
    printf("   2 ft cable reads %.2f m on %u-%u MHz\n", len, (unsigned)(L.cab.f_lo / 1000000), (unsigned)(L.cab.f_hi / 1000000));
    expect("a 2 ft cable is measured on the VHF/UHF sweep", (L.cab.flags & DT_CABLE_VALID) && L.cab.f_lo >= 45000000);
    expect("and reads within 5 cm", len > 0.56f && len < 0.66f); screen("cable_2ft");
    cab_len = 12.0; keyl("MEASURE"); len = 299792458.0f * 0.66f * L.cab.delay / 2;
    expect("a 12 m cable still reads on HF", (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & DT_CABLE_ALIAS) && L.cab.f_lo < 45000000 && len > 11.7f && len < 12.3f);
    cab_len = 4.0; keyl("MEASURE"); len = 299792458.0f * 0.66f * L.cab.delay / 2;
    expect("a 4 m cable reads right whichever sweep is kept", (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & DT_CABLE_ALIAS) && len > 3.9f && len < 4.1f);
    // Coax Test took cables under 15 m to the VHF/UHF sweep, which only follows 8.6 m here:
    // 30 to 45 ft read "Too long" and 49 ft read as shorted
    static const double ft[] = {6, 20, 30, 40, 45, 49, 50, 100};
    for (unsigned i = 0; i < sizeof ft / sizeof *ft; i++) {
      cab_len = ft[i] * 0.3048; cab_end = 1; L.cx_err = 0; L.cx_step = 1; l_cx_open();
      float got = 299792458.0f * 0.66f * L.cx.delay / 2 / 0.3048f;
      char name[64]; sprintf(name, "Coax Test, open step: %g ft of RG-58 reads right", ft[i]);
      expect(name, !L.cx_err && L.cx_step == 2 && fabsf(got - (float)ft[i]) < 0.3f);
    }
    cab_len = 12.0; cab_end = -1; L.cx_err = 0; L.cx_step = 1; l_cx_open();
    expect("a real short at 12 m is still refused at the open step", L.cx_err == L_CX_SHORTED);
    cab_end = 1; L.cx_step = 0;
    attached = PART_ANTENNA; l_go(LV_MENU, 0);
  }
  fails += golden_finish(argc, argv);
  printf("\n%s: %d failure(s)\n", fails ? "FAILED" : "ALL PASSED", fails);
  return fails != 0;
}
