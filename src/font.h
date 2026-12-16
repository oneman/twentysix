/* font.h - the pixel font every program here writes its text in.
 *
 * The 26 letters are the 5x5 letters of letters.h. The 10 digits and the
 * 32 dodads (punctuation) are drawn to go with them: 5 rows tall and
 * mostly 3 pixels wide, a few 1, 2, 4 or 5. Capitals are written as the
 * lowercase letters, the font has no others.
 *
 * The font is proportional: each glyph is as wide as its pixels, then one
 * blank column. A space is FONT_SPACE wide, the same as a digit, so
 * numbers padded with spaces still line up. Scale it up by drawing each
 * pixel as an s x s square; the fact windows use s = 2.
 */
#ifndef FONT_H
#define FONT_H

#include <stddef.h>

#include "letters.h"

#define FONT_H_PX 5     /* rows in every glyph */
#define FONT_SPACE 4    /* the advance of a space, and of a digit */

static const char *const FONT_DIGITS[10][GRID] = {
  { "###", "#.#", "#.#", "#.#", "###" },   /* 0 */
  { ".#.", "##.", ".#.", ".#.", "###" },   /* 1 */
  { "###", "..#", "###", "#..", "###" },   /* 2 */
  { "###", "..#", ".##", "..#", "###" },   /* 3 */
  { "#.#", "#.#", "###", "..#", "..#" },   /* 4 */
  { "###", "#..", "###", "..#", "###" },   /* 5 */
  { "###", "#..", "###", "#.#", "###" },   /* 6 */
  { "###", "..#", "..#", ".#.", ".#." },   /* 7 */
  { "###", "#.#", "###", "#.#", "###" },   /* 8 */
  { "###", "#.#", "###", "..#", "###" },   /* 9 */
};

/* the 32 dodads, in ASCII order; each row string is the glyph's width */
static const struct { char ch; const char *rows[GRID]; } FONT_DODADS[32] = {
  { '!', { "#", "#", "#", ".", "#" } },
  { '"', { "#.#", "#.#", "...", "...", "..." } },
  { '#', { ".#.#.", "#####", ".#.#.", "#####", ".#.#." } },
  { '$', { ".##", "##.", ".#.", ".##", "##." } },
  { '%', { "#.#", "..#", ".#.", "#..", "#.#" } },
  { '&', { ".#.", "#.#", ".#.", "##.", ".##" } },
  { '\'', { "#", "#", ".", ".", "." } },
  { '(', { ".#", "#.", "#.", "#.", ".#" } },
  { ')', { "#.", ".#", ".#", ".#", "#." } },
  { '*', { "...", "#.#", ".#.", "#.#", "..." } },
  { '+', { "...", ".#.", "###", ".#.", "..." } },
  { ',', { "..", "..", "..", ".#", "#." } },
  { '-', { "...", "...", "###", "...", "..." } },
  { '.', { ".", ".", ".", ".", "#" } },
  { '/', { "..#", "..#", ".#.", "#..", "#.." } },
  { ':', { ".", "#", ".", "#", "." } },
  { ';', { "..", ".#", "..", ".#", "#." } },
  { '<', { "..#", ".#.", "#..", ".#.", "..#" } },
  { '=', { "...", "###", "...", "###", "..." } },
  { '>', { "#..", ".#.", "..#", ".#.", "#.." } },
  { '?', { "###", "..#", ".##", "...", ".#." } },
  { '@', { ".#.", "#.#", "###", "#..", ".##" } },
  { '[', { "##", "#.", "#.", "#.", "##" } },
  { '\\', { "#..", "#..", ".#.", "..#", "..#" } },
  { ']', { "##", ".#", ".#", ".#", "##" } },
  { '^', { ".#.", "#.#", "...", "...", "..." } },
  { '_', { "...", "...", "...", "...", "###" } },
  { '`', { "#.", ".#", "..", "..", ".." } },
  { '{', { ".##", ".#.", "##.", ".#.", ".##" } },
  { '|', { "#", "#", "#", "#", "#" } },
  { '}', { "##.", ".#.", ".##", ".#.", "##." } },
  { '~', { ".....", ".#...", "#.#.#", "...#.", "....." } },
};

/* Point rows[] at the 5 rows of ch's glyph, set *first to its first
 * column, and return its width; 0 for a space or a character the font
 * does not have. */
static inline int font_glyph(int ch, const char *rows[GRID], int *first)
{
  int r, c, lo = GRID, hi = -1;
  size_t i;

  *first = 0;
  if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
  if (ch >= 'a' && ch <= 'z') {
    for (r = 0; r < GRID; r++) {
      rows[r] = LETTERS[ch - 'a'][r];
      for (c = 0; c < GRID; c++)
        if (rows[r][c] == '#') {
          if (c < lo) lo = c;
          if (c > hi) hi = c;
        }
    }
    *first = lo;
    return hi - lo + 1;
  }
  if (ch >= '0' && ch <= '9') {
    for (r = 0; r < GRID; r++) rows[r] = FONT_DIGITS[ch - '0'][r];
    return 3;
  }
  for (i = 0; i < sizeof FONT_DODADS / sizeof FONT_DODADS[0]; i++)
    if (FONT_DODADS[i].ch == ch) {
      for (r = 0; r < GRID; r++) rows[r] = FONT_DODADS[i].rows[r];
      for (c = 0; rows[0][c]; c++) ;
      return c;
    }
  return 0;
}

/* how far the pen moves for ch, in font pixels */
static inline int font_advance(int ch)
{
  const char *rows[GRID];
  int first, w = font_glyph(ch, rows, &first);
  return w ? w + 1 : FONT_SPACE;
}

/* the advance of the first n characters of s, in font pixels */
static inline int font_width(const char *s, size_t n)
{
  int w = 0;
  for (; n && *s; s++, n--) w += font_advance((unsigned char)*s);
  return w;
}

#endif
