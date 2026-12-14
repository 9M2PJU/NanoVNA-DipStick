/*
 * DipStick on the NanoVNA V2_2 / SAA-2N: what DipStick's C modules
 * (dt_ui.c, dt_analyzer.c) see of the host firmware.
 *
 * On the H4 these came from NanoVNA-D's nanovna.h, ui.c and plot.c. Here the
 * V2 firmware is C++, so the host side lives in dt_host.cpp (and a few hooks
 * in main2.cpp) behind the plain C functions declared below. The set of
 * names follows DipStick's PC simulator (tools/sim/dt_sim.c), which lists
 * exactly what the modules use.
 *
 * Only for C files. C++ host code includes dt_shared.h instead.
 *
 * GPL v3 or later, like DipStick and NanoVNA-D.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include "dt_shared.h"

//------------------------------------------------------------------------------
// Build switches DipStick checks
//------------------------------------------------------------------------------
#define __DT_ANALYZER__
#define __DT_UI__
#define __DT_ONLY__
#define __LCD_BRIGHTNESS__

//------------------------------------------------------------------------------
// Basic types and maths
//------------------------------------------------------------------------------
typedef uint32_t freq_t;          // V2_2 tops out at 3 GHz: fits
typedef uint32_t systime_t;       // milliseconds
#define MS2ST(ms) ((systime_t)(ms))

#define vna_isinff(x)  isinf(x)
#define vna_sqrtf(x)   sqrtf(x)
#define vna_fabsf(x)   fabsf(x)
#define vna_atan2f     atan2f
#define VNA_PI 3.14159265358979323846f
static inline void vna_sincosf(float a, float *sn, float *cs) { a *= 2 * VNA_PI; *sn = sinf(a); *cs = cosf(a); }
#define vna_log10f_x_10(x) (10.0f * log10f(x))

//------------------------------------------------------------------------------
// Sweep and calibration (values match the V2 firmware's common.hpp)
//------------------------------------------------------------------------------
#ifndef SWEEP_POINTS_MAX
#define SWEEP_POINTS_MAX 201
#endif
#define SWEEP_POINTS_MIN 21
#ifndef SAVEAREA_MAX
#define SAVEAREA_MAX 5
#endif
#define FREQUENCY_MIN 10000
#define FREQUENCY_MAX 3000000000U
enum { ST_START, ST_STOP, ST_CENTER, ST_SPAN, ST_CW };

#define CAL_LOAD  0
#define CAL_OPEN  1
#define CAL_SHORT 2
#define CAL_THRU  3
#define CAL_ISOLN 4                 // unused by DipStick on the V2
#define CALSTAT_LOAD  (1 << 0)
#define CALSTAT_OPEN  (1 << 1)
#define CALSTAT_SHORT (1 << 2)
#define CALSTAT_ED    CALSTAT_LOAD
#define CALSTAT_ES    (1 << 5)
#define CALSTAT_ER    (1 << 6)
#define CALSTAT_APPLY (1 << 8)

// Trace types and measure modes: DipStick sets them; the V2 has no classic
// plot in this build, so they are accepted and ignored.
enum { TRC_LOGMAG = 0, TRC_PHASE, TRC_DELAY, TRC_SMITH, TRC_POLAR, TRC_LINEAR, TRC_SWR, TRC_REAL, TRC_IMAG, TRC_R, TRC_X };
#define MEASURE_NONE        0
#define MEASURE_DT_ANALYZER 7
#define TRACES_MAX 4
#define MEASURE_UPD_SWEEP   0x01
static const struct { bool enabled; } trace[TRACES_MAX] = {{true}, {false}, {false}, {false}};
#define REDRAW_PLOT 0x01
#define REDRAW_ALL  0x02

// A saved slot as DipStick sees it: header fields only. The V2 keeps raw
// OPEN/SHORT/LOAD readings and interpolates them on every sweep change, so
// DipStick never touches calibration data directly here (no starters, no
// imports, no repair).
typedef struct {
  freq_t   _cal_frequency0, _cal_frequency1;   // the range the slot was calibrated over
  freq_t   _frequency0, _frequency1;
  uint16_t _cal_status, _sweep_points, _cal_sweep_points;
  uint8_t  _reserved;                           // DipStick's marks; always 0 on the V2
} properties_t;

// Live state, shared with the V2 firmware (dt_host.cpp sets the pointers)
extern float     measured[2][SWEEP_POINTS_MAX][2];   // V2: complexf measured[2][N], same layout
extern uint16_t *const dt_cal_status_ptr;             // -> current_props._cal_status
extern int16_t  *const dt_sweep_points_ptr;           // -> current_props._sweep_points
extern float   (*const dt_cal_data)[SWEEP_POINTS_MAX][2];   // -> current_props._cal_data (raw O/S/L)
#define cal_status   (*dt_cal_status_ptr)
#define sweep_points (*dt_sweep_points_ptr)
#define cal_data     dt_cal_data

// DipStick's settings bytes live in the V2 config (see dt_shared.h)
dt_config_t *dt_config(void);
#define config (*dt_config())

// What DipStick reads or writes of current_props
extern struct dt_current_props { uint8_t _reserved; } dt_cp;
#define current_props dt_cp

// Current sweep, and the range/points of the calibration in use (read-only)
freq_t dt_sweep_start(void);
freq_t dt_sweep_stop(void);
freq_t dt_host_cal_lo(void);
freq_t dt_host_cal_hi(void);
int    dt_cal_points(void);
#define frequency0       dt_sweep_start()
#define frequency1       dt_sweep_stop()
#define cal_frequency0   dt_host_cal_lo()
#define cal_frequency1   dt_host_cal_hi()
#define cal_sweep_points dt_cal_points()

const properties_t *get_properties(int id);   // NULL if the slot is empty or bad
int  load_properties(int id);                 // recall slot id (V2 caldata_recall)
int  caldata_save(int id);
bool caldata_verify(int id);
int  config_save(void);
void cal_collect(int type);                   // blocking: returns when the part is measured
void cal_done(void);
void set_sweep_points(int points);
void set_sweep_frequency(int type, freq_t f);
freq_t get_sweep_frequency(int type);
freq_t getFrequency(int i);
freq_t getFrequencyStep(void);
void dt_sweep_now(freq_t lo, freq_t hi, uint16_t points);   // blocking sweep, results in measured[]

static inline void set_trace_type(int t, int type, int ch) { (void)t; (void)type; (void)ch; }
static inline void set_trace_enable(int t, bool e) { (void)t; (void)e; }
static inline void plot_set_measure_mode(int m) { (void)m; }
static inline void request_to_redraw(int f) { (void)f; }
static inline void si5351_set_band_mode(int m) { (void)m; }   // H4 generator chip setting
static inline int  adc_vbat_read(void) { return -1; }         // V2_2: battery shown by LEDs only

//------------------------------------------------------------------------------
// Time
//------------------------------------------------------------------------------
systime_t chVTGetSystemTimeX(void);
void chThdSleepMilliseconds(int ms);

//------------------------------------------------------------------------------
// Screen (portrait rendering into spi_buffer, sent with lcd_bulk)
//------------------------------------------------------------------------------
#ifdef DISPLAY_ST7796
#define LCD_WIDTH  480               // landscape, as the touch panel reports
#define LCD_HEIGHT 320
#else
#define LCD_WIDTH  320               // 2.8" V2_2
#define LCD_HEIGHT 240
#endif
#define SPI_BUFFER_SIZE 2048         // pixels: the V2's two 1024-pixel DMA buffers as one
extern uint16_t ili9341_spi_buffers[SPI_BUFFER_SIZE];   // V2 globals are not name-mangled
#define spi_buffer ili9341_spi_buffers
void lcd_bulk(int x, int y, int w, int h);     // send w*h pixels from spi_buffer, waits for the DMA
void lcd_set_rotation(uint8_t r);              // DipStick's numbering: 0 landscape, 1/3 portrait
void lcd_set_flip(bool flip);
void lcd_setBrightness(int b);

//------------------------------------------------------------------------------
// Jog and touch, in the shape of NanoVNA-D's ui.c
//------------------------------------------------------------------------------
#define EVT_BUTTON_SINGLE_CLICK 0x01
#define EVT_BUTTON_DOUBLE_CLICK 0x02
#define EVT_BUTTON_DOWN_LONG    0x04
#define EVT_UP                  0x10
#define EVT_DOWN                0x20
#define EVT_TOUCH_NONE     0
#define EVT_TOUCH_DOWN     1
#define EVT_TOUCH_PRESSED  2
#define EVT_TOUCH_RELEASED 3
#define BUTTON_DOWN 0x01
#define BUTTON_PUSH 0x02
#define BUTTON_UP   0x04
#define OP_LEVER 0x01
#define OP_TOUCH 0x02
#define UI_NORMAL 0
extern uint8_t  operation_requested;
extern uint16_t last_button;
extern systime_t last_button_down_ticks;
uint16_t btn_check(void);
uint16_t btn_wait_release(void);
int  get_buttons(void);
int  touch_check(void);
#define touch_position dt_touch_position        // the V2's ui.cpp has its own of each
#define ui_mode_normal dt_ui_mode_normal
void touch_position(int *x, int *y);           // landscape pixels, calibrated
void ui_touch_cal_exec(void);
#ifndef DISPLAY_ST7796
int  dt_touch_needs_cal(void);              // 2.8": touch still on the V2 default, never calibrated here
#endif
bool dt_console_waiting(void);                 // a USB command waits for the screen: never, on the V2
void ui_mode_normal(void);
void ui_enter_dfu(void);                       // warm reset into the bootloader

//------------------------------------------------------------------------------
// Flash page for DipStick's saved results (just below the config/save areas)
//------------------------------------------------------------------------------
#define DT_RESULTS_SIZE 0x800
extern const uint32_t dt_results_addr;
#define DT_RESULTS_ADDR dt_results_addr
int flash_program_half_word_buffer(uint16_t *dst, uint16_t *src, uint32_t bytes);

//------------------------------------------------------------------------------
// DipStick's own declarations (from NanoVNA-D nanovna.h, DT section)
//------------------------------------------------------------------------------
typedef struct {
  freq_t lo, hi;
  const char *name;
} dt_band_t;
#define DT_BAND_COUNT     26   // with ADS-B 978 and 1090, as in nanovna.h for DT_V2
#define DT_BAND_HF_FIRST    0   // 160m .. 10m
#define DT_BAND_VU_FIRST   10   // 6m, 2m, 1.25m, 70cm, 33cm, 23cm
#define DT_BAND_LORA_FIRST 16   // LoRa 433 / 868 / 915
#define DT_BAND_SVC_FIRST  19   // Airband, MURS, Marine, GMRS/FRS, CB, ADS-B 978 / 1090
// Antenna Check operating mode: TARGET snaps to the midpoint of that
// mode's IARU segment for the current band and ITU region.
enum {
  DT_MODE_BAND = 0,   // whole-band center (default)
  DT_MODE_CW,
  DT_MODE_DIGI,
  DT_MODE_SSB,
  DT_MODE_AM,
  DT_MODE_FM,
  DT_MODE_COUNT
};
// ITU regions for band edges and MODE targets (IARU R1 / R2 / R3)
enum { DT_ITU_R1 = 1, DT_ITU_R2 = 2, DT_ITU_R3 = 3 };
extern const dt_band_t dt_bands[DT_BAND_COUNT];  // Region 2 base; use dt_band_lo/hi for edges
extern freq_t dt_target_freq;
extern int8_t dt_band;
extern int8_t dt_mode;
extern int8_t dt_itu;                        // DT_ITU_R1 .. DT_ITU_R3
void dt_enter(void);
int  dt_select_band(int b);
freq_t dt_band_lo(int b);                    // band edge for the current ITU region
freq_t dt_band_hi(int b);
freq_t dt_band_center(int b);
const char *dt_mode_name(int mode);
freq_t dt_mode_target(int band, int mode);   // 0 = mode not used on this band
void dt_mode_apply(void);                    // set dt_target_freq from band + mode
int  dt_mode_cycle(int dir);                 // next available mode, apply it
const char *dt_itu_name(int region);
void dt_itu_apply(int region);               // set region and refresh MODE target
int  dt_import_old_cal(void);
int  dt_cal_repair(void);
#define __DFU_SOFTWARE_MODE__        // Settings -> Firmware update: warm reset into the bootloader
#define DT_CAL_FROM_SD  0xD2
#define DT_CAL_IMPORTED 0xD1
#define DT_CAL_STARTER  0xD3
#define DT_LOG(...) do {} while (0)
void dt_tune_reset(void);
int  dt_tune_set(freq_t f);
void dt_tune_read(float *s, float *r, float *x);
int  dt_band_cal_slot(int b);
int  dt_any_cal_slot(void);
typedef struct {
  uint8_t flags;
  uint8_t stamp;
  float swr, r, x;
  freq_t f_dip, bw_lo, bw_hi;
} dt_result_t;
void  dt_analyze(dt_result_t *out);
float dt_swr_point(int i);
#define DT_CFG_FLAGS_RAW  config._reserved[1]
#define DT_FLAG_Z75       0x10
float dt_port_z(void);
typedef struct {
  uint8_t flags;
  float delay;
  float loss_lo, loss_hi;
  freq_t f_lo, f_hi;
} dt_cable_t;
#define DT_CABLE_VALID   0x01
#define DT_CABLE_SHORT   0x02
#define DT_CABLE_LOADED  0x04
#define DT_CABLE_ALIAS   0x08
void  dt_cable_analyze(dt_cable_t *c, freq_t f_lo, freq_t f_hi);
float dt_cable_loss_at(freq_t f);
int   dt_coaxtest_open(dt_cable_t *c);
float dt_coaxtest_z0(dt_cable_t *c);
int   dt_cal_slot_for(freq_t lo, freq_t hi);
void  dt_point(int i, float *gr, float *gi, float *r, float *x);
void  dt_at_freq(freq_t f, float *swr, float *r, float *x);
float dt_swr_at_freq(freq_t f);
bool dt_ui_active(void);
bool dt_ui_draw(uint16_t redraw);
void dt_ui_start(void);
void dt_ui_enter(void);

// S11 helpers DipStick's analyzer uses (from its dt_plot.c)
static inline float get_l(float re, float im) { return re * re + im * im; }
