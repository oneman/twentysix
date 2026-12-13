/* fact33x.c - fact 33 of doc/facts.txt, in an X window.
 *
 *   26 is the 11th Ulam number.
 *
 *   ./fact33x       the numbers from 1 to 26 with the Ulam numbers
 *                   numbered, and under each the ways it is a sum of two
 *                   different smaller Ulam numbers, as a bar: exactly one
 *                   way makes it the next Ulam number, so 19 to 25 (none
 *                   or several ways) are passed over and 26 = 8 + 18 is in
 *   ./fact33x N     up to the Nth Ulam number instead (3 to 60)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 60

static int u[MAXN], isu[400], n = 11;

static void find(void)
{
  int k = 2, v, i, j;
  u[0] = 1; u[1] = 2; isu[1] = 1; isu[2] = 2;
  for (v = 3; k < MAXN; v++) {
    int ways = 0;
    for (i = 0; i < k; i++) for (j = i + 1; j < k; j++) ways += u[i] + u[j] == v;
    if (ways == 1) { u[k++] = v; isu[v] = k; }
  }
}

static void draw(int w, int h)
{
  int top, last = u[n - 1], cell, v, i, j, x, y, base, unit, maxw = 1;
  int ways[400], pa[400], pb[400];
  char buf[160];

  if (n == 11) snprintf(buf, sizeof buf, "fact 33: 26 is the 11th Ulam number");
  else snprintf(buf, sizeof buf, "Ulam number %d is %d", n, last);
  top = fx_head(w, h, buf, "left/right: one Ulam number fewer or more   escape or q: quit");
  fw_text(MARGIN, top, "after 1 and 2, the next is the smallest number that is a sum of two "
          "different earlier ones in exactly one way", DIM);
  top += 2 * FW_CHAR_H;

  for (v = 3; v <= last; v++) {
    ways[v] = 0;
    for (i = 0; u[i] < v; i++)
      for (j = i + 1; u[j] < v; j++)
        if (u[i] + u[j] == v) { if (!ways[v]) { pa[v] = u[i]; pb[v] = u[j]; } ways[v]++; }
    if (ways[v] > maxw) maxw = ways[v];
  }
  cell = (w - 2 * MARGIN) / last;
  if (cell > 36) cell = 36;
  if (cell < 2) cell = 2;
  base = h - MARGIN - 5 * FW_CHAR_H;
  unit = (base - top - cell - 3 * FW_CHAR_H) / maxw;
  if (unit > 60) unit = 60;
  for (v = 1; v <= last; v++) {
    unsigned bg = isu[v] ? (v == last ? HOT : BLUE) : CELL;
    x = MARGIN + (v - 1) * cell;
    fw_fill(x + 1, top, cell - 2, cell - 2, bg);
    snprintf(buf, sizeof buf, "%d", v);
    fx_ctext(x, top + (cell - FW_CHAR_H) / 2, cell, buf, v == last ? DARK : FG);
    if (v >= 3) {
      int hgt = ways[v] * unit;
      unsigned c = ways[v] == 1 ? (v == last ? HOT : BLUEFG) : ways[v] ? RED : DIM;
      if (ways[v]) fw_fill(x + 2, base - hgt, cell - 4, hgt, c);
      else fw_fill(x + 2, base - 2, cell - 4, 2, c);
      snprintf(buf, sizeof buf, "%d", ways[v]);
      fx_ctext(x, base + 4, cell, buf, c);
    }
    if (isu[v] && cell >= 4 * FW_CHAR_W) {
      snprintf(buf, sizeof buf, "#%d", isu[v]);
      fx_ctext(x, top + cell + 2, cell, buf, v == last ? HOT : BLUEFG);
    }
  }
  fw_text(MARGIN, base + FW_CHAR_H + 8, "bars: the ways each number is a sum of two different "
          "smaller Ulam numbers (blue: exactly one, so it is the next Ulam number)", DIM);
  y = base + 2 * FW_CHAR_H + 14;
  snprintf(buf, sizeof buf, "%d = %d + %d, the one way, so %d is Ulam number %d", last, pa[last],
           pb[last], last, n);
  fw_text(MARGIN, y, buf, HOT);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 3 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  find();
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 3 || n > MAXN) { fprintf(stderr, "usage: fact33x [N]   (N from 3 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact33x", "twentysix fact 33: the 11th Ulam number")) return 1;
  fw_run(draw, key);
  return 0;
}
