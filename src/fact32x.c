/* fact32x.c - fact 32 of doc/facts.txt, in an X window.
 *
 *   10^2 + 24^2 = 26^2: the only right triangle with whole sides and
 *   hypotenuse 26.
 *
 *   ./fact32x       the 10-24-26 triangle with a square on each side,
 *                   ruled into unit cells: 100 + 576 = 676
 *   ./fact32x N     start at hypotenuse N instead (one with a triangle,
 *                   up to 100)
 *
 * Left and right (or - and +) step to the hypotenuse before or after,
 * showing each of its triangles in turn; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

static int ta[200], tb[200], tc[200], nt, cur;

static void find(void)
{
  int c, a, b;
  for (c = 1; c <= 100; c++)
    for (a = 1; 2 * a * a < c * c; a++)
      for (b = a; b < c; b++)
        if (a * a + b * b == c * c && nt < 200) { ta[nt] = a; tb[nt] = b; tc[nt] = c; nt++; }
}

static void draw(int w, int h)
{
  int a = ta[cur], b = tb[cur], c = tc[cur], top, u, ox, oy, i, x, y, k, same = 0;
  char buf[200];

  snprintf(buf, sizeof buf, c == 26 ? "fact 32: 10^2 + 24^2 = 26^2, the only right triangle with "
           "whole sides and hypotenuse 26" : "%d^2 + %d^2 = %d^2", a, b, c);
  top = fx_head(w, h, buf, "left/right: the triangle before or after   escape or q: quit");
  for (i = 0; i < nt; i++) same += tc[i] == c;

  /* x from -b to a + b, y from -a to a + b (y up), in units u */
  u = (w * 6 / 10 - 2 * MARGIN) / (a + 2 * b);
  if (u > (h - top - 2 * MARGIN) / (2 * a + b)) u = (h - top - 2 * MARGIN) / (2 * a + b);
  if (u < 1) u = 1;
  ox = MARGIN + b * u;
  oy = top + (a + b) * u;
#define X(px) (ox + (px) * u)
#define Y(py) (oy - (py) * u)
  /* square on a, below; on b, to the left */
  fw_fill(X(0), Y(0), a * u, a * u, BLUE);
  fw_fill(X(-b), Y(b), b * u, b * u, GREEN);
  if (u >= 4) {
    for (i = 1; i < a; i++) { fw_fill(X(i), Y(0), 1, a * u, BG); fw_fill(X(0), Y(-i), a * u, 1, BG); }
    for (i = 1; i < b; i++) { fw_fill(X(-i), Y(b), 1, b * u, BG); fw_fill(X(-b), Y(i), b * u, 1, BG); }
  }
  {
    int sq[8] = { X(a), Y(0), X(0), Y(b), X(b), Y(a + b), X(a + b), Y(a) };
    fw_poly(sq, 4, BROWN);
    if (u >= 4)
      for (i = 1; i < c; i++) {
        /* lines across the square, parallel to each pair of its sides */
        fw_line(X(a) + (X(0) - X(a)) * i / c, Y(0) + (Y(b) - Y(0)) * i / c,
                X(a + b) + (X(b) - X(a + b)) * i / c, Y(a) + (Y(a + b) - Y(a)) * i / c, 1, BG);
        fw_line(X(a) + (X(a + b) - X(a)) * i / c, Y(0) + (Y(a) - Y(0)) * i / c,
                X(0) + (X(b) - X(0)) * i / c, Y(b) + (Y(a + b) - Y(b)) * i / c, 1, BG);
      }
  }
  {
    int tri[6] = { X(0), Y(0), X(a), Y(0), X(0), Y(b) };
    fw_poly(tri, 3, HOT);
  }
  snprintf(buf, sizeof buf, "%d x %d = %d", a, a, a * a);
  fx_ctext(X(0), Y(-a / 2) - 6, a * u, buf, FG);
  snprintf(buf, sizeof buf, "%d x %d = %d", b, b, b * b);
  fx_ctext(X(-b), Y(b / 2) - 6, b * u, buf, FG);
  snprintf(buf, sizeof buf, "%d x %d = %d", c, c, c * c);
  fx_ctext(X(0), Y((a + b) / 2 + (a < b ? a : b) / 2) - 6, (a + b) * u, buf, FG);
#undef X
#undef Y

  x = w * 6 / 10 + MARGIN;
  y = top + 10;
  snprintf(buf, sizeof buf, "%d^2 + %d^2 = %d + %d = %d = %d^2", a, b, a * a, b * b, c * c, c);
  fw_text(x, y, buf, HOT);
  y += 2 * FW_CHAR_H;
  snprintf(buf, sizeof buf, "hypotenuse %d has %d triangle%s:", c, same, same == 1 ? "" : "s");
  fw_text(x, y, buf, DIM);
  for (i = 0, k = 0; i < nt; i++)
    if (tc[i] == c) {
      y += FW_CHAR_H + 4;
      snprintf(buf, sizeof buf, "  %d-%d-%d", ta[i], tb[i], c);
      fw_text(x, y, buf, i == cur ? HOT : FG);
      k++;
    }
  y += 2 * FW_CHAR_H;
  if (c == 26) {
    fw_text(x, y, "it is 2 x the 5-12-13 triangle:", DIM); y += FW_CHAR_H + 4;
    fw_text(x, y, "13 = 2^2 + 3^2 gives 3^2 - 2^2 = 5,", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "2 x 3 x 2 = 12 and 3^2 + 2^2 = 13;", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "26 = 1^2 + 5^2 gives none, 1 and 5", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "being both odd", FG); y += 2 * FW_CHAR_H;
  }
  fw_text(x, y, "hypotenuses up to 100:", DIM);
  y += FW_CHAR_H + 4;
  for (i = 0, x = w * 6 / 10 + MARGIN; i < nt; i++) {
    int len;
    if (i && tc[i] == tc[i - 1]) continue;
    len = snprintf(buf, sizeof buf, "%d", tc[i]);
    if (x + len * FW_CHAR_W > w - MARGIN) { x = w * 6 / 10 + MARGIN; y += FW_CHAR_H + 4; }
    if (tc[i] == c) fw_fill(x - 2, y - 1, len * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, tc[i] == c ? DARK : FG);
    x += (len + 1) * FW_CHAR_W;
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && cur + step >= 0 && cur + step < nt) { cur += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  int want = 26, i;
  find();
  if (argc > 1) want = atoi(argv[1]);
  for (cur = -1, i = nt - 1; i >= 0; i--) if (tc[i] == want) cur = i;
  if (cur < 0) { fprintf(stderr, "fact32x: no triangle with hypotenuse %d up to 100\n", want); return 2; }
  if (fx_open("fact32x", "twentysix fact 32: 10^2 + 24^2 = 26^2")) return 1;
  fw_run(draw, key);
  return 0;
}
