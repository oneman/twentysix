/* fact35x.c - fact 35 of doc/facts.txt, in an X window.
 *
 *   26 reaches 1 in 10 steps of the Collatz rule: 26 13 40 20 10 5 16
 *   8 4 2 1.
 *
 *   ./fact35x       the path from 26 as a row of bars, one per number,
 *                   halvings blue and 3n + 1 steps orange; under it the
 *                   number of steps for every start from 1 to 100, 26
 *                   marked among the other numbers that take 10
 *   ./fact35x N     the path from N instead (1 to 100000)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 100000

static long n = 26;

static int steps(long v) { int k = 0; while (v != 1) { v = v % 2 ? 3 * v + 1 : v / 2; k++; } return k; }

static void draw(int w, int h)
{
  long path[400], v, top = 1;
  int k = 0, i, x, y, bw, area, mid, maxs = 1, uselog;
  char buf[200];

  for (v = n; ; v = v % 2 ? 3 * v + 1 : v / 2) {
    if (k < 400) path[k++] = v;
    if (v > top) top = v;
    if (v == 1) break;
  }
  if (n == 26) snprintf(buf, sizeof buf, "fact 35: 26 reaches 1 in 10 steps: 26 13 40 20 10 5 16 8 4 2 1");
  else snprintf(buf, sizeof buf, "%ld reaches 1 in %d steps; the highest point is %ld", n, steps(n), top);
  y = fx_head(w, h, buf, "halve an even number, an odd n becomes 3n + 1   left/right: the start "
              "before or after   escape or q: quit");

  /* the path */
  mid = y + (h - y) * 55 / 100;
  area = mid - y - 2 * FW_CHAR_H;
  bw = (w - 2 * MARGIN) / k;
  if (bw > 60) bw = 60;
  if (bw < 1) bw = 1;
  uselog = top > 200;
  for (i = 0; i < k; i++) {
    int hgt = uselog ? (int)(area * log((double)path[i]) / log((double)top)) : (int)(area * path[i] / top);
    unsigned c = i + 1 < k ? (path[i] % 2 ? HOT : BLUEFG) : GREENFG;
    if (hgt < 2) hgt = 2;
    x = MARGIN + i * bw;
    fw_fill(x + (bw > 3), mid - FW_CHAR_H - 4 - hgt, bw - 2 * (bw > 3), hgt, c);
    snprintf(buf, sizeof buf, "%ld", path[i]);
    fx_ctext(x, mid - FW_CHAR_H - 2, bw, buf, FG);
  }
  if (uselog) fw_text(w - MARGIN - 25 * FW_CHAR_W, y, "(heights on a log scale)", DIM);

  /* steps for 1 to 100 */
  y = mid + 10;
  fw_text(MARGIN, y, "steps to reach 1 for each start from 1 to 100 (brown: the others that take as many as "
          "this one):", DIM);
  y += FW_CHAR_H + 6;
  bw = (w - 2 * MARGIN) / 100;
  for (i = 1; i <= 100; i++) if (steps(i) > maxs) maxs = steps(i);
  for (i = 1; i <= 100; i++) {
    int s = steps(i), hgt = (h - y - 3 * FW_CHAR_H) * s / maxs;
    unsigned c = i == n ? HOT : s == steps(n) ? BROWN : BLUE;
    fw_fill(MARGIN + (i - 1) * bw, h - 2 * FW_CHAR_H - 4 - hgt, bw - 1, hgt, c);
    if (i % 10 == 0 || i == 1 || i == n) {
      snprintf(buf, sizeof buf, "%d", i);
      fw_text(MARGIN + (i - 1) * bw, h - 2 * FW_CHAR_H, buf, i == n ? HOT : DIM);
    }
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 1 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atol(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact35x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact35x", "twentysix fact 35: Collatz from 26")) return 1;
  fw_run(draw, key);
  return 0;
}
