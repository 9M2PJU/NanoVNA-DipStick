/*
 * Types shared between DipStick's C modules and the V2 firmware's C++ code.
 * GPL v3 or later.
 */
#pragma once
#include <stdint.h>
#ifndef __cplusplus
#include <stdbool.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif
void dt_ui_landscape(bool on);                 // dt_ui.c: the touch calibration turns the screen with it

// DipStick's settings, kept inside the V2 config_t (saved with config_save).
// Field names match NanoVNA-D's config so DipStick's code reads unchanged.
typedef struct {
  uint8_t _reserved[3];     // [0] theme + coax, [1] flags, [2] last band + custom VF
  uint8_t _brightness;      // kept for DipStick's Settings; the V2_2 backlight is not dimmable
  uint8_t _band_mode;       // H4 generator chip choice; unused on the V2
} dt_config_t;

// Called by the V2 firmware
void dt_ui_start(void);
bool dt_ui_draw(uint16_t redraw);
extern bool dt_sweep_fresh;      // a completed sweep of what is swept now (DT-1.17): set by main2.cpp, cleared by dt_host_sweep_changed()
void dt_host_input(void);            // drain queued jog/touch events into DipStick

#ifdef __cplusplus
}
#endif
