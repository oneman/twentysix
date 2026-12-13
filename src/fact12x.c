/* fact12x.c - fact 12 of doc/facts.txt, in an X window.
 *
 *   0^2 + 1^2 + ... + 24^2 = 4900 = 70^2, so in 26 dimensions the vector
 *   rho = (0, 1, 2, ..., 24 | 70) has norm 0.
 *
 *   ./fact12x       on the left a square pyramid of cannonballs seen from
 *                   the side, layers of 1 x 1 down to 24 x 24 in turn blue
 *                   and green; on the right the same 4900 balls laid out
 *                   row by row in the same colours, filling a 70 x 70
 *                   square exactly. Along the bottom the 26 coordinates
 *                   of rho, the last one 70, and its norm 0.
 *   ./fact12x N     a pyramid of N layers instead (1 to 40): its balls
 *                   fill a square only for N = 1 and N = 24
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)
#define MAXN 40

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36 };

static int n = 24;

static long pyramid(long k) { return k * (k + 1) * (2 * k + 1) / 6; }
static long isqrt(long v) { long r = 0; while ((r + 1) * (r + 1) <= v) r++; return r; }
static unsigned layer(int k) { return k % 2 ? BLUE : GREEN; }

static void centre(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = (int)strlen(s) * FW_CHAR_W;
  if (tw <= w) fw_text(x + (w - tw) / 2, y, s, rgb);
}

static void draw(int w, int h)
{
  long s = pyramid(n), r = isqrt(s), side = r * r == s ? r : r + 1, i;
  int top = MARGIN + 3 * LINE, bottom = 5 * LINE + 10, room = h - top - bottom;
  int lw = (w - 3 * MARGIN) * 9 / 20, d, k, x, y, cell, sx, sy, dims = n + 2, bw;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 12: 0^2 + 1^2 + ... + 24^2 = 4900 = 70^2, so in 26 dimensions "
          "rho = (0, 1, 2, ..., 24 | 70) has norm 0", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4,
          "left/right: fewer or more layers   escape: quit", DIM);

  /* the pyramid from the side: layer k shows k balls of its k x k */
  snprintf(buf, sizeof buf, "a pyramid of %d layer%s, 1 x 1 down to %d x %d:", n,
           n > 1 ? "s" : "", n, n);
  fw_text(MARGIN, top - LINE, buf, DIM);
  d = (room - LINE) / n;
  if (d * n > lw - 8 * FW_CHAR_W) d = (lw - 8 * FW_CHAR_W) / n;
  if (d > 40) d = 40;
  if (d < 2) d = 2;
  for (k = 1; k <= n; k++) {
    int rowy = top + (k - 1) * d, x0 = MARGIN + 8 * FW_CHAR_W + (n - k) * d / 2;
    for (i = 0; i < k; i++)
      fw_disc(x0 + (int)i * d + d / 2, rowy + d / 2, d > 4 ? d / 2 - 1 : d / 2, layer(k));
    if (d >= FW_CHAR_H - 2 || k == n || k % 5 == 0) {
      snprintf(buf, sizeof buf, "%d", k * k);
      fw_text(MARGIN + 7 * FW_CHAR_W - (int)strlen(buf) * FW_CHAR_W, rowy + (d - FW_CHAR_H) / 2 + 1,
              buf, k % 2 ? BLUEFG : GREENFG);
    }
  }
  snprintf(buf, sizeof buf, "1 + 4 + ... + %d = %ld balls", n * n, s);
  fw_text(MARGIN, top + n * d + 6, buf, FG);

  /* the same balls in rows of side, layer by layer */
  sx = MARGIN + lw + MARGIN;
  cell = (room - LINE) / (int)side;
  if (cell * side > w - sx - MARGIN) cell = (w - sx - MARGIN) / (int)side;
  if (cell > 40) cell = 40;
  if (cell < 1) cell = 1;
  sy = top;
  snprintf(buf, sizeof buf, "the same %ld balls in rows of %ld:", s, side);
  fw_text(sx, top - LINE, buf, DIM);
  for (k = 1, i = 0; k <= n; k++) {
    long j;
    for (j = 0; j < (long)k * k; j++, i++)
      fw_fill(sx + (int)(i % side) * cell, sy + (int)(i / side) * cell,
              cell > 3 ? cell - 1 : cell, cell > 3 ? cell - 1 : cell, layer(k));
  }
  for (; i < side * side; i++)          /* the places left empty */
    if (cell > 3)
      fw_frame(sx + (int)(i % side) * cell, sy + (int)(i / side) * cell, cell - 1, cell - 1, 1, DIM);
    else
      fw_fill(sx + (int)(i % side) * cell, sy + (int)(i / side) * cell, cell, cell, CELL);
  if (r * r == s)
    fw_frame(sx - 3, sy - 3, (int)side * cell + 5, (int)side * cell + 5, 2, HOT);
  if (r * r == s)
    snprintf(buf, sizeof buf, "%ld = %ld x %ld: a square", s, r, r);
  else
    snprintf(buf, sizeof buf, "%ld is not a square: %ld^2 = %ld, %ld^2 = %ld (%ld places empty)",
             s, r, r * r, r + 1, (r + 1) * (r + 1), side * side - s);
  fw_text(sx, sy + (int)side * cell + 6, buf, r * r == s ? HOT : FG);

  /* rho, coordinate by coordinate */
  y = h - bottom + 4;
  snprintf(buf, sizeof buf, "in %d dimensions, with x.x = x1^2 + ... + x%d^2 - x%d^2 "
           "(%d of space, 1 of time):", dims, dims - 1, dims, dims - 1);
  fw_text(MARGIN, y, buf, DIM);
  y += LINE;
  bw = (w - 2 * MARGIN - 4 * FW_CHAR_W) / dims;
  if (bw > 34) bw = 34;
  fw_text(MARGIN, y + (bw - FW_CHAR_H) / 2 + 1, "rho", FG);
  x = MARGIN + 4 * FW_CHAR_W;
  for (k = 0; k < dims; k++) {
    int last = k == dims - 1, bx = x + k * bw + (last ? 6 : 0);
    unsigned c = last ? (r * r == s ? HOT : CELL) : CELL;
    fw_fill(bx + 1, y, bw - 2, bw - 2 < 24 ? bw - 2 : 24, c);
    snprintf(buf, sizeof buf, "%ld", last ? r : (long)k);
    centre(bx + 1, y + ((bw - 2 < 24 ? bw - 2 : 24) - FW_CHAR_H) / 2 + 1, bw - 2, buf,
           last && r * r == s ? DARK : FG);
    if (bw - 2 >= 12) {
      snprintf(buf, sizeof buf, "%d", k + 1);
      centre(bx + 1, y + 26, bw - 2, buf, last && dims == 26 ? HOT : DIM);
    }
  }
  y += 26 + LINE;
  snprintf(buf, sizeof buf, "rho.rho = 0^2 + 1^2 + ... + %d^2 - %ld^2 = %ld - %ld = %ld%s", n, r, s,
           r * r, s - r * r, r * r == s ? ": rho has norm 0" : "");
  fw_text(MARGIN, y, buf, r * r == s ? HOT : FG);
}

static int key(int c)
{
  switch (c) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact12x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  if (fw_open("twentysix fact 12: 24 layers of cannonballs make a 70 x 70 square", 1000, 640)) {
    fputs("fact12x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
