/*
 * DipStick on the NanoVNA V2_2 / SAA-2N: the host side.
 *
 * Implements, on top of the V2 firmware, the NanoVNA-D functions DipStick's
 * modules call (declared for C in dt_host.h). The few pieces that need the
 * main loop's private state (blocking sweeps and calibration) are in
 * main2.cpp under DT_V2.
 *
 * GPL v3 or later.
 */
#include <string.h>
#include <mculib/fastwiring.hpp>
#include "../common.hpp"
#include "../globals.hpp"
#include "../main.hpp"
#include "../flash.hpp"
#include "../ili9341.hpp"
#include "../uihw.hpp"
#ifndef DISPLAY_ST7796
#include <board.hpp>
#endif
#include "../ui.hpp"
#include "../plot.hpp"
#include "dt_shared.h"

using namespace mculib;

// Values from dt_host.h (NanoVNA-D's ui.c), which is C only
enum { EVT_SINGLE_CLICK_V2 = 0x01, EVT_DOWN_LONG_V2 = 0x04, EVT_UP_V2 = 0x10, EVT_DOWN_V2 = 0x20 };

// main2.cpp (DT_V2)
void dt_host_collect_blocking(int type);
void dt_host_sweep_blocking(void);
void dt_host_sweep_changed(void);
extern volatile uint32_t systemTimeCounter;

// Same layout as properties_t in dt_host.h (the C view of a slot header)
struct dt_props_view {
	uint32_t cal_f0, cal_f1, f0, f1;
	uint16_t cal_status_, sweep_points_, cal_sweep_points_;
	uint8_t reserved;
};

extern "C" {

//------------------------------------------------------------------------------
// Live state DipStick reads through pointers
//------------------------------------------------------------------------------
extern uint16_t *const dt_cal_status_ptr = &current_props._cal_status;
extern int16_t *const dt_sweep_points_ptr = &current_props._sweep_points;
extern float (*const dt_cal_data)[SWEEP_POINTS_MAX][2] =
	reinterpret_cast<float (*)[SWEEP_POINTS_MAX][2]>(current_props._cal_data);
static_assert(sizeof(complexf) == 2 * sizeof(float), "complexf must be two floats");

struct dt_current_props { uint8_t _reserved; } dt_cp;

uint8_t  operation_requested;
uint16_t last_button;
uint32_t last_button_down_ticks;

dt_config_t *dt_config(void) { return &config.dt; }

//------------------------------------------------------------------------------
// Time: milliseconds from the 40 kHz measurement timer's microsecond counter.
// Accumulated, so it does not jump when the 32-bit microsecond count wraps
// (every 71 minutes) as long as it is read at least that often.
//------------------------------------------------------------------------------
uint32_t chVTGetSystemTimeX(void) {
	static uint32_t last_us, ms, rem_us;
	uint32_t now = systemTimeCounter;
	uint32_t d = now - last_us + rem_us;
	last_us = now;
	ms += d / 1000;
	rem_us = d % 1000;
	return ms;
}
void chThdSleepMilliseconds(int ms) { delay(ms); }

//------------------------------------------------------------------------------
// Sweep
//------------------------------------------------------------------------------
uint32_t dt_sweep_start(void) { return (uint32_t) current_props.startFreqHz(); }
uint32_t dt_sweep_stop(void)  { return (uint32_t) current_props.stopFreqHz(); }
uint32_t getFrequency(int i)   { return (uint32_t) UIActions::frequencyAt(i); }
uint32_t getFrequencyStep(void) { return (uint32_t) current_props.stepFreqHz(); }
uint32_t get_sweep_frequency(int type) { return (uint32_t) UIActions::get_sweep_frequency(type); }
void set_sweep_points(int points) { UIActions::set_sweep_points(points); dt_host_sweep_changed(); }
void set_sweep_frequency(int type, uint32_t f) {
	UIActions::set_sweep_frequency((SweepParameter) type, (freqHz_t) f);
	dt_host_sweep_changed();
}
void dt_sweep_now(uint32_t lo, uint32_t hi, uint16_t points) {
	set_sweep_points(points);
	set_sweep_frequency(ST_START, lo);
	set_sweep_frequency(ST_STOP, hi);
	dt_host_sweep_blocking();
}

//------------------------------------------------------------------------------
// Calibration slots. The range of the calibration in use is tracked here: the
// V2 keeps it implicitly (the recalled slot's sweep), DipStick asks for it.
//------------------------------------------------------------------------------
static uint32_t cal_lo, cal_hi;
static int cal_pts;
static void cal_range_from(const properties_t *p) {
	cal_lo = (uint32_t) p->startFreqHz(); cal_hi = (uint32_t) p->stopFreqHz(); cal_pts = p->_sweep_points;
}
uint32_t dt_host_cal_lo(void) { return cal_lo; }
uint32_t dt_host_cal_hi(void) { return cal_hi; }
int dt_cal_points(void)     { return cal_pts; }
} // extern "C"
void dt_host_init(void) {                                   // after the V2 has recalled slot 0
	if (current_props._cal_status & CALSTAT_APPLY) cal_range_from(&current_props);
}
extern "C" {

static uint32_t slot_checksum(const void *start, size_t len) {   // as flash.cpp
	uint32_t *p = (uint32_t*)start;
	uint32_t *tail = (uint32_t*)((uint8_t*)start + len);
	uint32_t value = 0;
	while (p < tail)
		value = ((value << 1) | (value >> 31)) + *p++;   // __ROR(value, 31)
	return value;
}
static const properties_t *slot_ptr(int id) {
	if (id < 0 || id >= SAVEAREA_MAX) return nullptr;
	const properties_t *p = (const properties_t*) SAVEAREA(id);
	if (p->magic != CONFIG_MAGIC) return nullptr;
	if (slot_checksum(p, sizeof(properties_t) - 8) != p->checksum) return nullptr;
	return p;
}

const void *get_properties(int id) {
	static dt_props_view view[SAVEAREA_MAX];
	const properties_t *p = slot_ptr(id);
	if (!p) return nullptr;
	dt_props_view &v = view[id];
	v.cal_f0 = v.f0 = (uint32_t) p->startFreqHz();
	v.cal_f1 = v.f1 = (uint32_t) p->stopFreqHz();
	v.cal_status_ = p->_cal_status;
	v.sweep_points_ = v.cal_sweep_points_ = p->_sweep_points;
	v.reserved = 0;
	return &v;
}
int load_properties(int id) {
	int r = UIActions::caldata_recall(id);
	dt_host_sweep_changed();                     // a slot brings its own sweep range
	if (r == 0) cal_range_from(&current_props);
	return r;
}
int caldata_save(int id) {
	int r = UIActions::caldata_save(id);
	if (r == 0) cal_range_from(&current_props);
	return r;
}
bool caldata_verify(int id) {
	const properties_t *p = slot_ptr(id);
	return p && memcmp(p, &current_props, sizeof(properties_t)) == 0;
}
int config_save(void) { return UIActions::config_save(); }
void cal_collect(int type) {
	if (!(current_props._cal_status & (CALSTAT_LOAD | CALSTAT_OPEN | CALSTAT_SHORT)))
		cal_range_from(&current_props);       // first part of a new calibration: its range is this sweep
	dt_host_collect_blocking(type);
}
void cal_done(void) {
	UIActions::cal_done();
	cal_range_from(&current_props);
}

//------------------------------------------------------------------------------
// Screen. spi_buffer is ili9341_spi_buffers (the linker aliases the name):
// DipStick renders a strip into all 2048 pixels, then it goes out by DMA.
//------------------------------------------------------------------------------
void lcd_bulk(int x, int y, int w, int h) {
	ili9341_spi_buffer = ili9341_spi_buffers;
	ili9341_bulk(x, y, w, h);
	ili9341_spi_wait_bulk();              // the next strip is rendered into the same memory
	ili9341_spi_buffer = ili9341_spi_buffers;
}

// MADCTL values, DipStick's numbering: 0 landscape, 3 portrait, 1 the other
// portrait, 2 landscape upside down. On the H4 (and a stock V2) landscape is
// MV; the SAA-2N panel sits 180 degrees round (FLIP), so everything turns.
static constexpr uint8_t M_MY = 0x80, M_MX = 0x40, M_MV = 0x20, M_BGR = 0x08;
void lcd_set_rotation(uint8_t r) {
	static const uint8_t rot[4] = { M_MV, M_MY, M_MX | M_MY | M_MV, M_MX };   // H4 lcd.c
	bool flip = config.ui_options & UI_OPTIONS_FLIP;
	ili9341_set_madctl(rot[(r + (flip ? 2 : 0)) & 3] | M_BGR);
}
void lcd_set_flip(bool flip) { lcd_set_rotation(flip ? 2 : 0); }
void lcd_setBrightness(int b) { (void)b; }   // the V2_2 backlight is not dimmable

//------------------------------------------------------------------------------
// Jog and touch. The V2's button timer (20 Hz, interrupt) queues events here;
// the main loop hands them to DipStick one at a time through dt_host_next_op.
// The V2 driver repeats a held jog itself (Tick events), so DipStick's own
// hold loop is not used: get_buttons reports nothing held.
//------------------------------------------------------------------------------
static UIHW::UIEvent evq[16];
static volatile uint8_t evq_w, evq_r;
} // extern "C"
void dt_host_push_event(UIHW::UIEvent e) {                 // interrupt context
	uint8_t w = evq_w, n = (w + 1) & 15;
	if (n == evq_r) return;                                 // full: drop
	evq[w] = e;
	evq_w = n;
}
extern "C" {
static uint16_t btn_status, btn_release;
static int touch_phase;                                     // 1: a press is waiting to be reported
static int touch_x, touch_y;

#ifndef DISPLAY_ST7796
// 2.8": PENIRQ alone is not a touch. On the real unit, a hand on the S11/S21
// connectors couples enough noise to pull it low, and the junk position that
// comes with it often lands on the title (HELP). A real press also shows as
// pressure: z = Z1 + 4095 - Z2 is near 0 with nothing on the panel and in the
// hundreds or more under a finger or stylus (the XPT2046 datasheet's touch
// resistance measurement, as in the Stoffregen XPT2046_Touchscreen library).
constexpr int TOUCH_Z_MIN = 300;
static uint16_t xpt_read12(uint8_t ctrl) {                  // one 12-bit conversion, DFR, PENIRQ left on
	board::xpt2046.spiTransfer(ctrl, 8);
	uint32_t hi = board::xpt2046.spiTransfer(0, 8);
	uint32_t lo = board::xpt2046.spiTransfer(0, 8);
	return (uint16_t)((((hi << 8) | lo) >> 3) & 0x0fff);
}
static int touch_z(void) {
	board::xpt2046.spiSetCS(true);
	int z1 = xpt_read12(0xB0);                              // A = 011: Z1
	int z2 = xpt_read12(0xC0);                              // A = 100: Z2
	board::xpt2046.spiSetCS(false);
	return z1 + 4095 - z2;
}
static bool touch_raw(uint16_t &x, uint16_t &y) {
	return UIHW::touchPosition(x, y) && touch_z() >= TOUCH_Z_MIN;
}
#else
static inline bool touch_raw(uint16_t &x, uint16_t &y) { return UIHW::touchPosition(x, y); }
#endif

static bool read_touch(int *x, int *y) {                     // calibrated landscape pixels (V2 ui.cpp)
	uint16_t rx, ry;
	if (!touch_raw(rx, ry)) return false;
	if (config.ui_options & UI_OPTIONS_TOUCH_SWAP) { uint16_t t = rx; rx = ry; ry = t; }
	if (!config.touch_cal[2] || !config.touch_cal[3]) return false;      // not calibrated: no divide by zero
	int px = (int(rx) - config.touch_cal[0]) * 16 / config.touch_cal[2];
	int py = (int(ry) - config.touch_cal[1]) * 16 / config.touch_cal[3];
	if (config.ui_options & UI_OPTIONS_FLIP) { px = LCD_WIDTH - px; py = LCD_HEIGHT - py; }
	*x = px; *y = py;
	return true;
}

uint8_t dt_host_next_op(void) {
	while (evq_r != evq_w) {
		UIHW::UIEvent e = evq[evq_r];
		evq_r = (evq_r + 1) & 15;
		using B = UIHW::UIEventButtons; using T = UIHW::UIEventTypes;
		if (e.isJogLeft() || e.isJogRight()) {
			btn_status = e.isJogRight() ? EVT_UP_V2 : EVT_DOWN_V2;
			return 0x01;                                    // OP_LEVER
		}
		if (e.button == B::LeverCenter && e.type == T::Click) {
			btn_status = EVT_SINGLE_CLICK_V2; btn_release = EVT_SINGLE_CLICK_V2;
			return 0x01;
		}
		if (e.button == B::LeverCenter && e.type == T::LongPress) {
			btn_status = EVT_SINGLE_CLICK_V2; btn_release = EVT_DOWN_LONG_V2;
			return 0x01;
		}
		if (e.isTouchPress()) {
			if (!read_touch(&touch_x, &touch_y)) continue;      // already lifted
			touch_phase = 1;
			return 0x02;                                    // OP_TOUCH
		}
	}
	return 0;
}
uint16_t btn_check(void) { uint16_t s = btn_status; btn_status = 0; return s; }
uint16_t btn_wait_release(void) { return btn_release; }
int get_buttons(void) { return 0; }
// The H4's meaning: PRESSED / RELEASED once on the change, then DOWN while held and NONE
// while nothing touches. DT-1.13's dt_touch_wait_up() loops until NONE, so NONE must come.
static bool touch_last_down;
int touch_check(void) {
	if (touch_phase == 1) { touch_phase = 0; touch_last_down = true; return 2; }   // EVT_TOUCH_PRESSED
	int x, y;
	bool down = read_touch(&x, &y);
	if (!down && touch_last_down) { touch_last_down = false; return 3; }       // EVT_TOUCH_RELEASED
	return down ? 1 : 0;                                     // EVT_TOUCH_DOWN : EVT_TOUCH_NONE
}
void dt_touch_position(int *x, int *y) { *x = touch_x; *y = touch_y; }

// Touch calibration: three crosses, on DipStick's input path. DipStick has
// already turned the screen to landscape. The V2's own routine uses two corners:
// hard to reach at the bezel, and they can't tell a panel whose X and Y are
// swapped. The crosses are TOUCH_INSET in from the corners, and the third one
// shows a swap.
constexpr int TOUCH_INSET = LCD_WIDTH >= 480 ? 40 : 28;
struct touch_pt { int x, y; };

static bool touch_lifted(uint32_t us) {                     // nothing touching for this long (a bounce restarts it)
	uint16_t x, y;                                          // never the result: a read during the lift is garbage
	uint32_t t0 = systemTimeCounter;
	while (systemTimeCounter - t0 < us)
		if (touch_raw(x, y)) return false;
	return true;
}
// One touch: the average of the first reads of a firm press. false: cancelled with the jog.
static bool wait_touch_raw(touch_pt *p) {
	constexpr int N = 8;
	for (;;) {
		while (evq_r == evq_w) {}
		UIHW::UIEvent e = evq[evq_r];
		evq_r = (evq_r + 1) & 15;
		if (e.button == UIHW::UIEventButtons::LeverCenter && e.type == UIHW::UIEventTypes::Click) return false;
		if (!e.isTouchPress()) continue;
		int sx = 0, sy = 0, n = 0;
		uint16_t x, y;
		while (n < N && touch_raw(x, y)) { sx += x; sy += y; n++; }
		while (!touch_lifted(100000)) {}
		evq_r = evq_w;
		if (n < N) continue;                                // too short: wait for another
		p->x = sx / N; p->y = sy / N;
		return true;
	}
}
static void cross_screen(int cx, int cy, const char *msg) {
	ili9341_set_foreground(0xffff);
	ili9341_set_background(RGB565(0, 0, 0));
	ili9341_fill(0, 0, LCD_WIDTH, LCD_HEIGHT, 0x0000);
	ili9341_line(cx - 16, cy, cx + 16, cy);
	ili9341_line(cx, cy - 16, cx, cy + 16);
	// 2.8": centre the longer line (26 5x7 glyphs); the 4" keeps upstream's x = 130
	const int tx = LCD_WIDTH >= 480 ? 130 : (LCD_WIDTH - 26 * 5) / 2;
	ili9341_drawstring(msg, tx, LCD_HEIGHT / 2 - 10);
	ili9341_drawstring("Press the jog in to cancel", tx, LCD_HEIGHT / 2 + 10);
}
// counts over span pixels -> counts per 16 pixels, rounded
static int touch_scale(int d, int span) { return (d * 16 + (d < 0 ? -span : span) / 2) / span; }
static int iabs(int v) { return v < 0 ? -v : v; }
static void touch_cal_run(void) {
	const int L = TOUCH_INSET, R = LCD_WIDTH - TOUCH_INSET, T = TOUCH_INSET, B = LCD_HEIGHT - TOUCH_INSET;
	touch_pt a, b, c;                                       // upper left, upper right, lower right
	const char *msg = "Touch the cross, 1 of 3";
	evq_r = evq_w;
	for (;;) {
		cross_screen(L, T, msg);
		if (!wait_touch_raw(&a)) return;
		cross_screen(R, T, "Touch the cross, 2 of 3");
		if (!wait_touch_raw(&b)) return;
		cross_screen(R, B, "Touch the cross, 3 of 3");
		if (!wait_touch_raw(&c)) return;
		bool swap = iabs(b.y - a.y) > iabs(b.x - a.x);      // along the top edge only X may change
		if (swap) for (touch_pt *p : { &a, &b, &c }) { int t = p->x; p->x = p->y; p->y = t; }
		int x1 = a.x, x2 = (b.x + c.x) / 2, y1 = (a.y + b.y) / 2, y2 = c.y;
		int w = x2 - x1, h = y2 - y1;
		// expect about 1500 and 1350 counts: refuse crosses that were missed
		if (iabs(w) < 600 || iabs(h) < 600 || iabs(b.x - c.x) > iabs(w) / 5 || iabs(a.y - b.y) > iabs(h) / 5) {
			msg = "Not clear, again: 1 of 3";
			continue;
		}
		if (config.ui_options & UI_OPTIONS_FLIP) { w = -w; h = -h; }     // stored for the unflipped picture, as the V2 does
		int sx = touch_scale(w, R - L), sy = touch_scale(h, B - T);
		// anchored on the middle of the screen, so what rounding is left is halved
		config.touch_cal[0] = (x1 + x2) / 2 - sx * (LCD_WIDTH / 2) / 16;
		config.touch_cal[1] = (y1 + y2) / 2 - sy * (LCD_HEIGHT / 2) / 16;
		config.touch_cal[2] = sx;
		config.touch_cal[3] = sy;
		if (swap) config.ui_options |= UI_OPTIONS_TOUCH_SWAP;
		else      config.ui_options &= ~UI_OPTIONS_TOUCH_SWAP;
		UIActions::config_save();
		return;
	}
}
// DipStick leaves turning the screen to its host since DT-1.16: landscape for the
// crosses, then back to portrait and redraw, also when the jog cancels.
void ui_touch_cal_exec(void) {
	dt_ui_landscape(true);
	touch_cal_run();
	dt_ui_landscape(false);
}
#ifndef DISPLAY_ST7796
// 2.8": the touch is still on the V2 default from globals.cpp. That default is
// generic: on a panel with other offsets, or X and Y swapped, taps land
// elsewhere (on the title, which opens HELP). Only the three crosses find this
// unit's values; once they are saved the numbers no longer match the default.
int dt_touch_needs_cal(void) {
	return config.touch_cal[0] == 1950 && config.touch_cal[1] == 1900 &&
	       config.touch_cal[2] == -90 && config.touch_cal[3] == -120 &&
	       !(config.ui_options & UI_OPTIONS_TOUCH_SWAP);
}
#endif
// USB commands here are handled between draws, never queued behind one: nothing to wait for
bool dt_console_waiting(void) { return false; }
void dt_ui_mode_normal(void) {}
// The bootloader never touches the screen and the panel keeps its picture
// through the reset, so draw what the bootloader can't: like the stock
// firmware's DFU text, this stays up until the unit restarts. Drawn in the
// current portrait rotation: the driver doesn't clip to LCD_WIDTH.
void ui_enter_dfu(void) {
	ili9341_spi_wait_bulk();
	ili9341_spi_buffer = ili9341_spi_buffers;
	ili9341_fill(0, 0, LCD_HEIGHT, LCD_WIDTH, RGB565(0, 0, 0));   // portrait
	ili9341_set_background(RGB565(0, 0, 0));
	ili9341_set_foreground(RGB565(255, 212, 0));            // DipStick yellow
	ili9341_drawstring_size("FIRMWARE", 16, 40, 3);
	ili9341_drawstring_size("UPDATE", 16, 78, 3);
	ili9341_set_foreground(0xffff);
	ili9341_drawstring_size("Bootloader ready.", 16, 130, 2);
	ili9341_drawstring_size("Connect USB and run", 16, 170, 2);
	ili9341_drawstring_size("bootload_firmware.py", 16, 194, 2);
	ili9341_set_foreground(RGB565(176, 176, 176));
	ili9341_drawstring_size("To cancel: switch off", 16, 250, 2);
	ili9341_drawstring_size("and on again.", 16, 274, 2);
	ili9341_spi_wait_bulk();
	UIActions::enterBootload();
}

//------------------------------------------------------------------------------
// Saved results: one flash page just below the config and save areas
//------------------------------------------------------------------------------
extern const uint32_t dt_results_addr = DT_RESULTS_BEGIN;
int flash_program_half_word_buffer(uint16_t *dst, uint16_t *src, uint32_t bytes) {
	return flash_program_data((uint32_t) dst, (uint8_t*) src, bytes) == 0 ? 0 : -1;
}

} // extern "C"
