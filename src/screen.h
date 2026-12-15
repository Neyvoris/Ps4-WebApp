/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>

/* All drawing uses a 1280x720 layout, scaled to the real buffer size. */
enum { UI_WIDTH = 1280, UI_HEIGHT = 720 };

/* VideoOut wants A8B8G8R8: 0xAABBGGRR in memory. */
#define RGB(r, g, b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

int screen_open(void);
void screen_close(void);
int screen_is_open(void);

/* Start a frame. Returns 0 when no buffer is free yet (skip this frame). */
int screen_begin(void);
void screen_present(void);

void draw_clear(uint32_t color);
void draw_rect(int x, int y, int w, int h, uint32_t color);
void draw_frame(int x, int y, int w, int h, int thickness, uint32_t color);
/* 8x8 bitmap text, each glyph scale*8 layout pixels. Clipped to max_w (0: no limit). */
void draw_text(int x, int y, int scale, uint32_t color, const char *text, int max_w);
int text_width(int scale, const char *text);
