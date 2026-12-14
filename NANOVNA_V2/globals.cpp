#include "globals.hpp"
#include "ili9341.hpp"
#include <board.hpp>

volatile bool sweep_enabled = true;
int16_t vbat;

uint8_t registers[registerSize];

int16_t lastsaveid = 0;

config_t config = {
  .magic =             CONFIG_MAGIC,
  .dac_value =         1922,
  .grid_color =        DEFAULT_GRID_COLOR,
  .menu_normal_color = DEFAULT_MENU_COLOR,
  .menu_active_color = DEFAULT_MENU_ACTIVE_COLOR,
  .trace_color =       { DEFAULT_TRACE_1_COLOR, DEFAULT_TRACE_2_COLOR, DEFAULT_TRACE_3_COLOR, DEFAULT_TRACE_4_COLOR },
#ifndef DISPLAY_ST7796
  .touch_cal =         { 1950, 1900, -90, -120 },  //{ 620, 600, 160, 190 }, // 2.8 display module (dt_touch_needs_cal() tests for these)
#else
  .touch_cal =         { 1977, 1945, -61, -91 },   // 4' display module
#endif
  .default_loadcal =   0,
  .harmonic_freq_threshold = 300000000,
#ifndef DEFAULT_UI_OPTIONS
#define DEFAULT_UI_OPTIONS 0
#endif
  .ui_options =        DEFAULT_UI_OPTIONS,  // SAA-2N (Zeenko) panel is mounted 180 deg: build with -DDEFAULT_UI_OPTIONS=UI_OPTIONS_FLIP
#ifdef DT_V2
#ifdef DISPLAY_ST7796
  .dt =                { {0, 0x01, 0}, 0, 0 },  // DipStick flags: DT_FLAG_ROT_ALT = upright on the SAA-2N
#else
  .dt =                { {0, 0x00, 0}, 0, 0 },  // 2.8" V2_2: the panel is not turned, the default portrait is upright
#endif
#endif
  .checksum =          0
};

properties_t current_props;

#ifndef DT_V2
complexf measuredFreqDomain[2][SWEEP_POINTS_MAX] alignas(8);
#endif
complexf measured[2][SWEEP_POINTS_MAX] alignas(8);

volatile EcalStates ecalState = ECAL_STATE_MEASURING;

__attribute__((used))
volatile int MEASUREMENT_NPERIODS_NORMAL = BOARD_MEASUREMENT_NPERIODS_NORMAL;
__attribute__((used))
volatile int MEASUREMENT_NPERIODS_CALIBRATING = BOARD_MEASUREMENT_NPERIODS_CALIBRATING;
__attribute__((used))
volatile int MEASUREMENT_ECAL_INTERVAL = BOARD_MEASUREMENT_ECAL_INTERVAL;
__attribute__((used))
volatile int MEASUREMENT_NWAIT_SWITCH = BOARD_MEASUREMENT_NWAIT_SWITCH;

uistat_t uistat = {
 digit: 6,
 digit_mode: 0,
 current_trace: 0,
 value: 0,
 lever_mode: LM_MARKER,
 previous_marker: 0,
 marker_search_mode: MarkerSearchModes::Max,
 marker_tracking: false,
 marker_delta: false
};

