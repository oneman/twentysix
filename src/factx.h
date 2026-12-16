/* factx.h - small pieces shared by the window programs of facts 30 on:
 * the colours, the title and help lines, centred text and the usual
 * keys. Include after factwin.h. */
#ifndef FACTX_H
#define FACTX_H

#include <stdio.h>
#include <string.h>

#include "font.h"

#define MARGIN 16
#define PI 3.14159265358979323846

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36, ONE = 0x1c1f24,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       BROWN = 0x7a4f1a, HOT = 0xffb347, RED = 0xff6b6b, PURPLE = 0xe5a0ff,
       CYAN = 0x6fdcdc, DARK = 0x14161a };

/* clear the window and write the title and the help line; returns the
 * y where the picture can start */
static inline int fx_head(int w, int h, const char *title, const char *help)
{
  int y = MARGIN;
  fw_fill(0, 0, w, h, BG);
  y += fw_wrap(MARGIN, y, w - 2 * MARGIN, title, FG);
  y += fw_wrap(MARGIN, y, w - 2 * MARGIN, help, DIM);
  return y + FW_CHAR_H;
}

/* text centred in a box w wide starting at x, if it fits */
static inline void fx_ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  if (w >= tw + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
}

/* the usual keys: -1 quit, +1 / -1 step in *step, 0 nothing */
static inline int fx_key(int k, int *step)
{
  *step = 0;
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS: *step = 1; return 1;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS: *step = -1; return 1;
  }
  return 0;
}

/* open the window or say why not */
static inline int fx_open(const char *prog, const char *title)
{
  if (fw_open(title, FW_W, FW_H)) {
    fprintf(stderr, "%s: cannot open the X display\n", prog);
    return 1;
  }
  return 0;
}

/* big text in the pixel font of font.h, each pixel a scale x scale
 * square (with a gap between squares once they are big). A character
 * takes FONT_W x FONT_H squares; returns the width drawn. */
static inline int fx_bigw(const char *s, int scale) { return font_width(s, strlen(s)) * scale; }

static inline int fx_big(int x, int y, int scale, const char *s, unsigned rgb)
{
  int x0 = x, r, c, sq = scale - (scale > 3);
  for (; *s; s++, x += FONT_W * scale) {
    const unsigned char *g = font_glyph((unsigned char)*s);
    for (r = 0; r < FONT_H; r++)
      for (c = 0; c < FONT_W; c++)
        if (g[r] & 0x80 >> c) fw_fill(x + c * scale, y + r * scale, sq, sq, rgb);
  }
  return x - x0;
}

#endif
