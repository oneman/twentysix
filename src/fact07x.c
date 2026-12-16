/* fact07x.c - fact 7 of doc/facts.txt, in an X window.
 *
 *   26 = 1^2 + 5^2 is its only sum of two squares, and 26 = 1^2 + 3^2 +
 *   4^2 is its only sum of three nonzero squares.
 *
 *   ./fact07x       the squares drawn as tiles of unit cells: 1 and 25
 *                   (a 1 x 1 and a 5 x 5), and 1, 9 and 16 (1 x 1, 3 x 3,
 *                   4 x 4), each set 26 cells
 *   ./fact07x N     the same for N (1 to 200)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 200
#define MAXR 32

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       HOT = 0xffb347, DARK = 0x14161a };

static int n = 26;
static int r2[MAXR][3], n2, r3[MAXR][3], n3;    /* the sides of each way */

static int issq(int v) { int r = 0; while ((r + 1) * (r + 1) <= v) r++; return r * r == v; }
static int root(int v) { int r = 0; while ((r + 1) * (r + 1) <= v) r++; return r; }

static void find(void)
{
  int a, b;
  n2 = n3 = 0;
  for (a = 0; 2 * a * a <= n; a++)
    if (issq(n - a * a) && n2 < MAXR) { r2[n2][0] = a; r2[n2++][1] = root(n - a * a); }
  for (a = 1; 3 * a * a <= n; a++)
    for (b = a; a * a + 2 * b * b <= n; b++)
      if (issq(n - a * a - b * b) && n3 < MAXR) {
        r3[n3][0] = a; r3[n3][1] = b; r3[n3++][2] = root(n - a * a - b * b);
      }
}

static void ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  if (w >= tw + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
}

/* a side x side tile of unit cells, bottom left at (x, base) */
static void tile(int x, int base, int side, int u, unsigned fill, unsigned edge)
{
  int i;
  char buf[32];
  if (!side) return;
  fw_fill(x, base - side * u, side * u, side * u, fill);
  if (u >= 5)
    for (i = 1; i < side; i++) {
      fw_fill(x + i * u, base - side * u, 1, side * u, BG);
      fw_fill(x, base - i * u, side * u, 1, BG);
    }
  fw_frame(x, base - side * u, side * u, side * u, 1, edge);
  snprintf(buf, sizeof buf, "%d^2", side);
  ctext(x, base + 4, side * u < 4 * FW_CHAR_W ? 4 * FW_CHAR_W : side * u, buf, edge);
}

/* the width of a row of ways at block size u */
static int span(int (*r)[3], int cnt, int k, int u)
{
  int i, j, x = 0;
  for (i = 0; i < cnt; i++) {
    for (j = 0; j < k; j++)
      if (r[i][j]) x += (r[i][j] * u < 4 * FW_CHAR_W ? 4 * FW_CHAR_W : r[i][j] * u) + 3 * FW_CHAR_W;
    x += 9 * FW_CHAR_W;
  }
  return x;
}

/* one row of the ways with k squares each, all at one block size */
static void row(int x0, int y0, int w, int hgt, int (*r)[3], int cnt, int k, unsigned fill,
                unsigned edge)
{
  int i, j, u, tall = 1, gap = 3 * FW_CHAR_W, x, base;
  char buf[64];
  for (i = 0; i < cnt; i++)
    for (j = 0; j < k; j++)
      if (r[i][j] > tall) tall = r[i][j];
  u = (hgt - 2 * FW_CHAR_H - 8) / tall;
  if (u > 40) u = 40;
  while (u > 1 && span(r, cnt, k, u) > w) u--;
  if (u < 1) u = 1;
  base = y0 + tall * u;
  for (i = 0, x = x0; i < cnt; i++) {
    for (j = 0; j < k; j++) {
      if (!r[i][j]) continue;
      if (j && r[i][j - 1]) fw_text(x - gap + (gap - FW_CHAR_W) / 2, base - FW_CHAR_H, "+", DIM);
      tile(x, base, r[i][j], u, fill, edge);
      x += (r[i][j] * u < 4 * FW_CHAR_W ? 4 * FW_CHAR_W : r[i][j] * u) + gap;
    }
    snprintf(buf, sizeof buf, "= %d", n);
    fw_text(x - gap + 4, base - FW_CHAR_H, buf, n == 26 ? HOT : FG);
    x += 6 * FW_CHAR_W;
  }
}

/* the search: for two squares a^2 + b^2 (a <= b), for three what is left
 * after a^2 + b^2 (1 <= a <= b), lit when it is c^2 with c >= b */
static void table(int x0, int y0, int w, int hgt, int k)
{
  int lo = k == 2 ? 0 : 1, top = root(n), a, b, cell, nc = top - lo + 1, nr, digits = 1, m;
  char buf[32];
  for (a = lo; 2 * a * a < n + (k == 2); a++) ;
  nr = a - lo;
  for (m = n; m >= 10; m /= 10) digits++;
  fw_text(x0, y0, k == 2 ? "every a^2 + b^2 with a <= b:" :
          "what is left after a^2 + b^2, lit if it is c^2, c >= b:", DIM);
  y0 += FW_CHAR_H + 8;
  if (nc < 1) return;
  cell = w / (nc + 1);
  if (cell > (hgt - FW_CHAR_H - 8) / (nr + 1)) cell = (hgt - FW_CHAR_H - 8) / (nr + 1);
  if (cell > 60) cell = 60;
  if (cell < 4) cell = 4;
  for (b = lo; b <= top; b++) {
    snprintf(buf, sizeof buf, "%d", b);
    ctext(x0 + (b - lo + 1) * cell, y0 + (cell - FW_CHAR_H) / 2, cell, buf, DIM);
  }
  for (a = lo; 2 * a * a < n + (k == 2); a++) {
    int y = y0 + (a - lo + 1) * cell;
    snprintf(buf, sizeof buf, "%d", a);
    ctext(x0, y + (cell - FW_CHAR_H) / 2, cell, buf, DIM);
    for (b = a; b <= top; b++) {
      int x = x0 + (b - lo + 1) * cell, v = a * a + b * b, pad = cell > 8, hit, other = 0;
      unsigned bg = CELL, fg = DIM;
      if (k == 3) {
        v = n - v;
        if (v < 1) continue;
        hit = issq(v) && root(v) >= b;
        other = issq(v) && !hit;
      } else hit = v == n;
      if (hit) { bg = n == 26 ? HOT : k == 2 ? BLUE : GREEN; fg = n == 26 ? DARK : FG; }
      fw_fill(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, bg);
      if (other && cell > 8) fw_frame(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, 1,
                                      k == 2 ? BLUEFG : GREENFG);
      snprintf(buf, sizeof buf, "%d", v);
      if (cell >= FW_CHAR_H + 2 && cell >= digits * FW_CHAR_W + 2)
        ctext(x, y + (cell - FW_CHAR_H) / 2, cell, buf, fg);
    }
  }
}

static void section(int y, int w, int hgt, int k)
{
  int tablex = w / 2;
  int (*r)[3] = k == 2 ? r2 : r3, cnt = k == 2 ? n2 : n3, i, len;
  char buf[300];

  len = snprintf(buf, sizeof buf, "%d as a sum of %s: %d way%s", n,
                 k == 2 ? "two squares" : "three nonzero squares", cnt, cnt == 1 ? "" : "s");
  for (i = 0; i < cnt && i < 2; i++)
    len += snprintf(buf + len, sizeof buf - len, k == 2 ? "%s %d + %d" : "%s %d + %d + %d",
                    i ? "," : ":", r[i][0] * r[i][0], r[i][1] * r[i][1], r[i][2] * r[i][2]);
  if (cnt > 2) snprintf(buf + len, sizeof buf - len, ", ...");
  fw_text(MARGIN, y, buf, k == 2 ? BLUEFG : GREENFG);
  table(tablex, y, w - MARGIN - tablex, hgt, k);
  y += FW_CHAR_H + 10;
  if (cnt) {
    row(MARGIN, y, tablex - 2 * MARGIN, hgt - FW_CHAR_H - 10, r, cnt, k, k == 2 ? BLUE : GREEN,
        k == 2 ? BLUEFG : GREENFG);
  } else {
    int m = n;
    while (m % 4 == 0) m /= 4;
    fw_text(MARGIN, y + 10, k == 3 && m % 8 == 7 ?
            "none: it is 4^k x (8m + 7), and no three squares make such a number" : "none", DIM);
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), bottom = 2 * (FW_CHAR_H + 6), hgt;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  if (n == 26)
    fw_text(MARGIN, MARGIN, "fact 7: 26 = 1^2 + 5^2 is its only sum of two squares, and "
            "26 = 1^2 + 3^2 + 4^2 its only sum of three nonzero squares", FG);
  else {
    snprintf(buf, sizeof buf, "%d is a sum of two squares in %d way%s and of three nonzero "
             "squares in %d way%s", n, n2, n2 == 1 ? "" : "s", n3, n3 == 1 ? "" : "s");
    fw_text(MARGIN, MARGIN, buf, FG);
  }
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: the number before or after   "
          "escape or q: quit", DIM);
  hgt = (h - top - bottom - MARGIN) / 2;
  section(top, w, hgt - 10, 2);
  section(top + hgt + 10, w, hgt - 10, 3);
  snprintf(buf, sizeof buf, "each set of tiles holds %d unit cells; order does not count, "
           "and 0^2 counts only in a sum of two", n);
  fw_text(MARGIN, h - MARGIN - FW_CHAR_H, buf, DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; find(); return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; find(); return 1; }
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
      fprintf(stderr, "usage: fact07x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  find();
  if (fw_open("twentysix fact 7: 26 as sums of squares", FW_W, FW_H)) {
    fputs("fact07x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
