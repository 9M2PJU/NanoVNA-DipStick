/*
 * DipStick build: the stock V2 graph (plot.cpp) and menus (ui.cpp) are left
 * out, as DipStick draws the whole screen. These are the few plot hooks the
 * measurement code in main2.cpp still sets or calls. GPL v3 or later.
 */
#include <mculib/small_function.hpp>
#include "../common.hpp"
#include "../plot.hpp"

uint16_t redraw_request = 0;
bool plot_shadeCells = false;
small_function<freqHz_t(int index)> plot_getFrequencyAt;
small_function<void()> plot_tick;

void plot_init(void) {}
void update_grid(void) {}
void plot_into_index(complexf measured[2][SWEEP_POINTS_MAX]) { (void)measured; }
void force_set_markmap(void) {}
void draw_all_cells(bool flush_markmap) { (void)flush_markmap; }

// The firmware never exits, so static destructors never run. Registering them
// costs newlib's 400-byte atexit table in RAM; this stub drops it.
extern "C" int __aeabi_atexit(void *, void (*)(void *), void *) { return 0; }
