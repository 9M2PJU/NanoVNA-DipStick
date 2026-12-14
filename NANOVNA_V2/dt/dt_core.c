/*
 * DipStick's controller and analyzer, built for the NanoVNA V2_2 / SAA-2N.
 *
 * On the H4, dt_analyzer.c was included from measure.c and dt_ui.c from the
 * end of ui.c. Here they share this one C translation unit, compiled against
 * dt_host.h; the V2 side is dt_host.cpp.
 *
 * GPL v3 or later.
 */
#include "dt_host.h"

// S11 value helpers (DipStick's dt_plot.c, unchanged maths)
static float linear(int i, const float *v) { (void)i; return vna_sqrtf(get_l(v[0], v[1])); }
static void dt_rereference(const float *v, float *o);

static float swr(int i, const float *v) {
  float g[2];
  dt_rereference(v, g);
  float x = linear(i, g);
  if (x > 0.99f) return INFINITY;
  return (1.0f + x) / (1.0f - x);
}

static float resistance(int i, const float *v) {
  (void)i;
  float dr = 1.0f - v[0], di = -v[1];
  return vna_fabsf(2.0f * 50.0f * dr / get_l(dr, di) - 50.0f);
}

static float reactance(int i, const float *v) {
  (void)i;
  float dr = 1.0f - v[0], di = -v[1];
  return -2.0f * 50.0f * di / get_l(dr, di);
}

// The H4's stock-layout import does not apply: the V2 keeps its own layout
int dt_import_old_cal(void) { return 0; }

#include "dt_analyzer.c"
#include "dt_ui.c"

// Input bridge: dt_host.cpp queues jog and touch events from the V2's button
// timer; the main loop calls this when it is idle. Each queued event becomes
// one pass of DipStick's input handler, as operation_requested did on the H4.
uint8_t dt_host_next_op(void);      // dt_host.cpp: OP_LEVER, OP_TOUCH or 0
void dt_host_input(void) {
  uint8_t op;
  while ((op = dt_host_next_op()) != 0) {
    operation_requested = op;
    dt_ui_input();
    operation_requested = 0;
  }
}
