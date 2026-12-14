/*
 * Dude Tested UI drawing layer: a small display list rendered in horizontal
 * strips (bands) into one pixel buffer, then sent to the LCD. Everything in a
 * band is composed before it is sent, so anti-aliased text blends into the
 * real background and nothing flickers.
 *
 * Pure C with no firmware dependencies, so it also runs on a PC to render
 * pixel-exact previews.
 *
 * GPL v3 or later, same as NanoVNA-D.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "dt_fonts.h"

#ifdef DT_V2_28
#define DT_W 240                              // the 2.8" V2_2 (ILI9341, 240 x 320 portrait): see DT_SMALL
#define DT_H 320
#else
#define DT_W 320
#ifdef DT_FV2
#define DT_H 532                              // the F V2's 800 lines at one and a half: all but two of them used
#else
#define DT_H 480
#endif
#endif

// The screens are laid out on a 320 x 480 grid. A denser panel draws the same layout with
// more real pixels: DT_SCALE2 is real pixels per layout pixel, times two.
//   2 = one to one (the H4)      3 = one and a half (the 480 x 800 NanoVNA-F V2, 480 x 798 used)
// Bigger scales need fonts drawn at that scale (tools/dtfont.py <dir> 1.5).
#ifndef DT_SCALE2
#define DT_SCALE2 2
#endif
#define DT_PX(v) (((v) * DT_SCALE2) >> 1)     // layout coordinate -> real pixel
#define DT_DW DT_PX(DT_W)                     // real pixels across and down
#define DT_DH DT_PX(DT_H)

typedef uint16_t dt_color_t;                 // standard RGB565
#define DT_RGB(r, g, b) ((dt_color_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

enum { DT_LEFT = 0, DT_CENTER = 1, DT_RIGHT = 2 };

// Memory for the display list (prims, points, text). Must be set before the
// first frame; DT_GFX_MEMORY bytes are enough for any screen.
#define DT_GFX_MEMORY 7168
void dt_gfx_set_memory(void *mem, uint32_t size);

// Start a new frame (clears the display list)
void dt_gfx_begin(dt_color_t background);

// Primitives (coordinates in portrait pixels, 320 x 480)
void dt_rect(int x, int y, int w, int h, dt_color_t c);
void dt_frame(int x, int y, int w, int h, int t, dt_color_t c);
void dt_hline(int x, int y, int w, int t, dt_color_t c);
void dt_vline(int x, int y, int h, int t, dt_color_t c);
void dt_hdash(int x, int y, int w, int t, int on, int off, dt_color_t c);
void dt_vdash(int x, int y, int h, int t, int on, int off, dt_color_t c);
void dt_poly(const int16_t *xy, int n, dt_color_t c);                 // filled polygon, n points
void dt_polyline(const int16_t *xy, int n, int thick, dt_color_t c);  // open line, n points
// 1-bit image (n x n modules, rows of `stride` bytes, MSB first, 1 = drawn), each module scale x scale px
void dt_bits(int x, int y, const uint8_t *bits, int n, int stride, int scale, dt_color_t c);
// Text: y is the top of the font's line box; x is the anchor for the alignment
void dt_text(int x, int y, const dt_font_t *f, dt_color_t c, int align, const char *s);
int  dt_text_width(const dt_font_t *f, const char *s);
// Copy a string into the frame's text pool (for strings built on the stack)
const char *dt_strdup(const char *s);

// Render layout rows [y0, y1) through a pixel buffer of buf_pixels pixels.
// flush() receives each finished band, DT_DW real pixels wide, y and h in real pixels:
// pixels are byte-swapped RGB565, ready for the LCD.
typedef void (*dt_flush_t)(int y, int h, const uint16_t *buf);
void dt_gfx_render(int y0, int y1, uint16_t *buf, int buf_pixels, dt_flush_t flush);

// Frame statistics (for tests)
int dt_gfx_prim_count(void);
int dt_gfx_overflow(void);
