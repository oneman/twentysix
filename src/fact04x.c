/* fact04x.c - fact 4 of doc/facts.txt, in an X window.
 *
 *   26 is the only number between a square and a cube.
 *
 *   ./fact04x       the numbers 1 to 120 in rows of 30, squares green,
 *                   cubes blue, with a bar under each number whose left
 *                   half lights when the number before it is a square and
 *                   right half when the number after it is a cube: only
 *                   26 lights both. Under that, for each cube y^3 from
 *                   2^3, how far the squares just below (up) and just
 *                   above (down) are, on a log scale: a number fits
 *                   between a square and a cube only at a distance of 2,
 *                   and only 3^3 = 27 and 5^2 = 25 are that far apart
 *   ./fact04x N     chart the cubes up to N^3 instead (N from 4 to 5000)
 *
 * Left and right (or - and +) halve or double N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define COLS 30
#define LAST 120
#define MAXY 5000

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       SQ = 0x2f6b3f, SQFG = 0x6fdc6f, CU = 0x2f4f7f, CUFG = 0x7fb4ff,
       HOT = 0xffb347, DARK = 0x14161a, GRID = 0x23272e };

static int ymax = 40;

static long long isqrt(long long v)
{
  long long r = (long long)sqrt((double)v);
  while (r * r > v) r--;
  while ((r + 1) * (r + 1) <= v) r++;
  return r;
}

static int issquare(long long v) { long long r = isqrt(v); return v > 0 && r * r == v; }
static int iscube(long long v)
{
  long long r = (long long)llround(cbrt((double)v));
  return v > 0 && r * r * r == v;
}

static void label(int x, int y, int cw, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  if (cw >= tw + 2) fw_text(x + (cw - tw) / 2, y, s, rgb);
}

static void grid(int x0, int y0, int cell)
{
  int n;
  char buf[16];
  for (n = 1; n <= LAST; n++) {
    int x = x0 + (n - 1) % COLS * cell, y = y0 + (n - 1) / COLS * cell, pad = cell > 8 ? 2 : 0;
    int s = issquare(n), c = iscube(n), bh = cell / 6 > 2 ? cell / 6 : 2;
    int iw = cell - 2 * pad, ih = cell - 2 * pad - bh - 1;
    unsigned fg = s ? SQFG : c ? CUFG : DIM;
    fw_fill(x + pad, y + pad, iw, ih, n == 26 ? HOT : s ? SQ : c ? CU : CELL);
    if (s && c) fw_fill(x + pad + iw / 2, y + pad, iw - iw / 2, ih, CU);  /* 1 and 64 */
    snprintf(buf, sizeof buf, "%d", n);
    if (ih >= FW_CHAR_H) label(x + pad, y + pad + (ih - FW_CHAR_H) / 2, iw, buf,
                               n == 26 ? DARK : s || c ? FG : fg);
    /* the neighbour bar: left half for n - 1 square, right half for n + 1 cube */
    fw_fill(x + pad, y + cell - pad - bh, iw / 2 - 1, bh, issquare(n - 1) ? SQFG : GRID);
    fw_fill(x + pad + iw / 2, y + cell - pad - bh, iw - iw / 2, bh, iscube(n + 1) ? CUFG : GRID);
  }
}

/* log10 scale: the pixel height of v in [1, 10^dec] over a half of height hh */
static int lh(double v, int dec, int hh) { return v < 1 ? 0 : (int)(log10(v) / dec * hh + 0.5) + 2; }

/* how far the square below the cube y^3 is (*up) and the square above (*dn) */
static void gaps(int y, long long *up, long long *dn)
{
  long long c = (long long)y * y * y, r = isqrt(c), sb = r * r == c ? r - 1 : r;
  *up = c - sb * sb;
  *dn = (r + 1) * (r + 1) - c;
}

static void chart(int x0, int y0, int w, int h)
{
  int n = ymax - 1, cols = n < w ? n : w, bw = w / cols, hh, axis, dec, y, k, i, lab, cw;
  long long top = 1, up, dn;
  char buf[96];

  if (bw > 64) bw = 64;
  cw = cols * bw;
  for (y = 2; y <= ymax; y++) {
    gaps(y, &up, &dn);
    if (up > top) top = up;
    if (dn > top) top = dn;
  }
  for (dec = 1; pow(10, dec) < top; dec++) ;
  snprintf(buf, sizeof buf, "%d", ymax);
  lab = cols == n && bw >= fw_textw(buf) + 2;
  fw_text(x0, y0, "for each cube y^3, y along the middle: up, how far down the square below "
          "it is; down, how far up the square above it is (log scale)", DIM);
  y0 += FW_CHAR_H + 8 + FW_CHAR_H / 2;            /* room for the top decade's label */
  hh = (h - FW_CHAR_H - 8 - FW_CHAR_H - 6 - FW_CHAR_H) / 2;
  axis = y0 + hh;

  /* the decades */
  for (k = 0; k <= dec; k++) {
    int d = lh(pow(10, k), dec, hh);
    fw_fill(x0, axis - d, cw, 1, GRID);
    fw_fill(x0, axis + FW_CHAR_H + 6 + d, cw, 1, GRID);
    snprintf(buf, sizeof buf, "%.0f", pow(10, k));
    if (k) fw_text(x0 + cw + 4, axis - d - FW_CHAR_H / 2, buf, DIM);
    if (k) fw_text(x0 + cw + 4, axis + FW_CHAR_H + 6 + d - FW_CHAR_H / 2, buf, DIM);
  }
  /* one bar per cube, or with more cubes than pixels the closest in each column */
  for (i = 0; i < cols; i++) {
    int y1 = 2 + (int)((long long)i * n / cols), y2 = 2 + (int)((long long)(i + 1) * n / cols);
    int x = x0 + i * bw, pad = bw > 5 ? 1 : 0, d, hot = y1 <= 3 && 3 < y2;
    long long bu = -1, bd = -1;
    for (y = y1; y < y2; y++) {
      gaps(y, &up, &dn);
      if (bu < 0 || up < bu) bu = up;
      if (bd < 0 || dn < bd) bd = dn;
    }
    d = lh((double)bu, dec, hh);
    fw_fill(x + pad, axis - d, bw - 2 * pad, d, hot ? HOT : SQ);
    if (lab && d >= FW_CHAR_H + 2) {
      snprintf(buf, sizeof buf, "%lld", bu);
      label(x, axis - d + 1, bw, buf, hot ? DARK : FG);
    }
    d = lh((double)bd, dec, hh);
    fw_fill(x + pad, axis + FW_CHAR_H + 6, bw - 2 * pad, d, CU);
    if (lab && d >= FW_CHAR_H + 2) {
      snprintf(buf, sizeof buf, "%lld", bd);
      label(x, axis + FW_CHAR_H + 6 + d - FW_CHAR_H - 1, bw, buf, FG);
    }
    if (lab) {
      snprintf(buf, sizeof buf, "%d", y1);
      label(x, axis + 3, bw, buf, hot ? HOT : DIM);
    }
  }
  /* the distance 2 that fits exactly one number between */
  k = lh(2, dec, hh);
  fw_fill(x0, axis - k, cw, 2, HOT);
  fw_fill(x0, axis + FW_CHAR_H + 6 + k - 1, cw, 2, HOT);
  fw_text(x0 + cw + 4, axis - k - FW_CHAR_H / 2, "2", HOT);
  fw_text(x0 + cw + 4, axis + FW_CHAR_H + 6 + k - FW_CHAR_H / 2, "2", HOT);
  if (!lab) {
    snprintf(buf, sizeof buf, "y from 2 to %d%s", ymax,
             cols < n ? ", the closest square in each column of cubes" : "");
    fw_text(x0, axis + 3, buf, DIM);
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 2 * (FW_CHAR_H + 4) + 8, bottom = 2 * (FW_CHAR_H + 6) + MARGIN + 6;
  int cell = (w - 2 * MARGIN) / COLS, rows = LAST / COLS, y;
  char buf[200];

  if (cell * rows > (h - top - bottom) * 2 / 5) cell = (h - top - bottom) * 2 / 5 / rows;
  if (cell < 4) cell = 4;
  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 4: 26 is the only number between a square and a cube", FG);
  snprintf(buf, sizeof buf, "left/right: chart fewer or more cubes (now up to %d^3)   "
           "escape or q: quit", ymax);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, buf, DIM);

  grid(MARGIN, top, cell);
  y = top + rows * cell + 4;
  {
    int x = MARGIN;
    fw_fill(x, y + 6, 12, 12, SQ);
    x += 18 + fw_text(x + 18, y, "square", SQFG) + FW_CHAR_W;
    fw_fill(x, y + 6, 12, 12, CU);
    x += 18 + fw_text(x + 18, y, "cube", CUFG) + FW_CHAR_W;
    fw_text(x, y, "bar under n: left half if n - 1 is a square, right half if "
            "n + 1 is a cube", DIM);
  }

  y += FW_CHAR_H + 16;
  chart(MARGIN, y, w - 2 * MARGIN - 6 * FW_CHAR_W, h - y - bottom - 8);

  y = h - bottom;
  fw_text(MARGIN, y, "25 = 5^2 and 27 = 3^3: 26 is the one number with a square just "
          "below it and a cube just above", HOT);
  fw_text(MARGIN, y + FW_CHAR_H + 6, "Fermat claimed and Euler proved that y^3 = x^2 + 2 "
          "has only x = 5, y = 3: no other cube is 2 from a square", FG);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (ymax * 2 <= MAXY) { ymax *= 2; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (ymax / 2 >= 4) { ymax /= 2; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 4 || a > MAXY) {
      fprintf(stderr, "usage: fact04x [N]   (chart the cubes up to N^3, N from 4 to %d)\n", MAXY);
      return 2;
    }
    ymax = a;
  }
  if (fw_open("twentysix fact 4: between a square and a cube", FW_W, FW_H)) {
    fputs("fact04x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
