/* fact58x.c - fact 58 of doc/facts.txt, in an X window.
 *
 *   33 is the first occurrence of zero in pi: the first 0 is at position
 *   33, and 0 is the last of the ten digits to appear.
 *
 *   ./fact58x       the first 40 digits of pi in rows, by position (the 3
 *                   is position 1), with the first of each digit lit and
 *                   the first 0 in orange; beside them the digits in the
 *                   order they appear and a plot of how many have appeared
 *   ./fact58x N     the same for strings of N digits (1 or 2): the last
 *                   of the 100 pairs to appear is 68, at position 606
 *
 * Left and right (or - and +) change N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"
#include "pigrid.h"

static int n = 1, first[3][100], last[3];
static unsigned col[PG_MAX + 1];

static void draw(int w, int h)
{
  int top, gw, shown, k, v, x, y, m = n == 1 ? 10 : 100, *f = first[n], lp = f[last[n]];
  int px, py, pw, ph, seen, ox, oy;
  char buf[160];

  top = fx_head(w, h, "fact 58: 33 is the first occurrence of zero in pi, the last of the ten digits to appear",
                "left / right: digits or pairs; escape or q: quit");
  shown = (lp + n - 1 + 9) / 10 * 10;
  if (shown < 40) shown = 40;
  for (k = 1; k <= shown; k++) {
    v = n == 1 ? pg[k] : pg[k] * 10 + pg[k + 1];
    col[k] = f[v] != k ? 0 : v == last[n] ? HOT : n == 1 ? GREENFG : 0;
    if (n == 2 && k == lp + 1) col[k] = HOT;
  }
  gw = (w - 2 * MARGIN) * 60 / 100;
  y = top + pg_draw(MARGIN, top, gw, h - top - MARGIN - 4 * FW_CHAR_H, shown, col) + 10;
  x = MARGIN + 5 * FW_CHAR_W + 6;
  if (n == 1) {
    fw_text(x, y, "0 first at position 33 (decimal place 32), the last of the ten digits", HOT);
    y += FW_CHAR_H + 4;
    fw_text(x, y, "green: the first of each other digit, all in by position 14", GREENFG);
  } else {
    snprintf(buf, sizeof buf, "%02d first at position %d (decimal place %d), the last of the 100 pairs",
             last[n], lp, lp - 1);
    fw_text(x, y, buf, HOT);
  }

  /* the panel: the order they appear, then how many have appeared */
  x = MARGIN + gw + 30;
  y = top;
  if (n == 1) {
    fw_text(x, y, "the digits in the order they appear:", DIM);
    y += FW_CHAR_H + 6;
    for (k = 1; k <= 33; k++)
      if (f[pg[k]] == k) {
        snprintf(buf, sizeof buf, "%d at %2d", pg[k], k);
        fw_text(x, y, buf, pg[k] ? FG : HOT);
        fw_fill(x + 9 * FW_CHAR_W, y + 3, k * (w - MARGIN - x - 10 * FW_CHAR_W) / 33, FW_CHAR_H - 6,
                pg[k] ? GREEN : HOT);
        y += FW_CHAR_H + 3;
      }
    y += FW_CHAR_H;
  }
  fw_text(x, y, n == 1 ? "digits seen, by position:" : "pairs seen, by position:", DIM);
  y += FW_CHAR_H + 6;
  px = x + 4 * FW_CHAR_W;
  pw = w - MARGIN - px;
  ph = h - MARGIN - y - 2 * FW_CHAR_H;
  if (ph > 200) ph = 200;
  py = y + ph;
  fw_line(px, py, px + pw, py, 1, DIM);
  fw_line(px, py, px, py - ph, 1, DIM);
  snprintf(buf, sizeof buf, "%d", m);
  fw_text(px - 1 - (int)strlen(buf) * FW_CHAR_W - 4, py - ph - FW_CHAR_H / 2, buf, DIM);
  fw_text(px - FW_CHAR_W - 4, py - FW_CHAR_H / 2, "0", DIM);
  ox = px; oy = py;
  for (seen = 0, k = 1; k <= lp; k++) {
    v = n == 1 ? pg[k] : pg[k] * 10 + pg[k + 1];
    if (f[v] != k) continue;
    seen++;
    x = px + (int)((long)k * pw / lp);
    y = py - seen * ph / m;
    fw_line(ox, oy, x, oy, 1, FG);
    fw_line(x, oy, x, y, 1, FG);
    ox = x; oy = y;
  }
  fw_disc(ox, oy, 3, HOT);
  snprintf(buf, sizeof buf, "%d", lp);
  fw_text(ox - (int)strlen(buf) * FW_CHAR_W, py + 4, buf, HOT);
  fw_text(px, py + 4, "1", DIM);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (r <= 0) return r;
  if (n + step < 1 || n + step > 2) return 0;
  n += step;
  return 1;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > 2) { fprintf(stderr, "usage: fact58x [N]   (N = 1 or 2)\n"); return 2; }
  }
  if (pg_init()) { fprintf(stderr, "fact58x: out of memory\n"); return 1; }
  pi_firsts(pg, PG_MAX, 1, first[1], &last[1]);
  pi_firsts(pg, PG_MAX, 2, first[2], &last[2]);
  if (fx_open("fact58x", "twentysix fact 58: the first 0 in pi is at position 33")) return 1;
  fw_run(draw, key);
  return 0;
}
