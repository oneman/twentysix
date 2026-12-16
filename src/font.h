/* font.h - the pixel font every program here writes its text in.
 *
 * Ryan's 8x12 pixel font, the one nsachat uses: src/gui_font.h is
 * nsachat's c/gui_font.h, copied unchanged. Every character takes a cell
 * 8 pixels wide and 12 tall (most glyphs use 7 x 10 of it; g j p q y and
 * a few marks reach into the last two rows), so text is monospaced. Each
 * row is a byte, the top bit the leftmost pixel. Scale it up by drawing
 * each pixel as an s x s square; the windows use s = 2.
 */
#ifndef FONT_INCLUDED
#define FONT_INCLUDED

#include <stddef.h>

#include "gui_font.h"

#define FONT_W TC_FONT_W   /* the cell, and the advance of every character */
#define FONT_H TC_FONT_H

/* the 12 rows of ch's glyph; a blank one for anything not printable
 * ASCII (k_font starts with space to ~, one after another) */
static inline const unsigned char *font_glyph(int ch)
{
  if (ch < 32 || ch > 126) ch = ' ';
  return k_font[ch - 32].rows;
}

/* the advance of the first n characters of s, in font pixels */
static inline int font_width(const char *s, size_t n)
{
  int w = 0;
  for (; n && *s; s++, n--) w += FONT_W;
  return w;
}

#endif
