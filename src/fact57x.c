/* fact57x.c - fact 57 of doc/facts.txt, in an X window.
 *
 *   Position 26 of pi holds the first single digit repeated: the 33 at
 *   positions 25 and 26 is the first time a digit comes twice in a row.
 *   It comes just after 26 repeats (fact 56).
 *
 *   ./fact57x       the first 40 digits of pi in rows, by position (the 3
 *                   is position 1), with the 33 lit and the two 26s of
 *                   fact 56 in blue; beside them the first run of each
 *                   length 2 to 6
 *   ./fact57x N     the first run of N equal digits (2 to 6), with the
 *                   digits up to it
 *
 * Left and right (or - and +) change N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"
#include "pigrid.h"

static int n = 2, run[7], ra, rb;       /* run[k]: where the first k in a row start */
static unsigned col[PG_MAX + 1];

static void draw(int w, int h)
{
  int top, gw, shown, k, x, y, a = run[n];
  char buf[160];

  top = fx_head(w, h, "fact 57: position 26 of pi holds the first single digit repeated: 33 at positions 25 and 26",
                "left / right: how many in a row; escape or q: quit");
  shown = (a + n - 1 + 9) / 10 * 10;
  if (shown < 40) shown = 40;
  for (k = 1; k <= shown; k++)
    col[k] = k >= a && k < a + n ? HOT : n == 2 && (k == ra || k == ra + 1 || k == rb || k == rb + 1) ? BLUEFG : 0;
  gw = (w - 2 * MARGIN) * 60 / 100;
  y = top + pg_draw(MARGIN, top, gw, h - top - MARGIN - 4 * FW_CHAR_H, shown, col) + 10;
  x = MARGIN + 5 * FW_CHAR_W + 6;
  for (k = 0; k < n; k++) buf[k] = '0' + pg[a];
  snprintf(buf + n, sizeof buf - n, " at positions %d to %d (decimal places %d to %d)", a, a + n - 1, a - 1, a + n - 2);
  fw_text(x, y, buf, HOT);
  y += FW_CHAR_H + 4;
  if (n == 2) fw_text(x, y, "blue: 26 and 26 again (fact 56), which ends at position 23, before it", BLUEFG);
  else {
    snprintf(buf, sizeof buf, "no %d equal digits in a row before position %d", n, a);
    fw_text(x, y, buf, DIM);
  }

  /* the panel */
  x = MARGIN + gw + 30;
  y = top;
  fw_text(x, y, "the first run of N equal digits:", DIM);
  y += FW_CHAR_H + 6;
  fw_text(x, y, " N   digits   positions", DIM);
  y += FW_CHAR_H + 4;
  for (k = 2; k <= 6; k++) {
    char s[8];
    memset(s, '0' + pg[run[k]], k);
    s[k] = 0;
    snprintf(buf, sizeof buf, "%2d   %-6s   %3d to %3d", k, s, run[k], run[k] + k - 1);
    fw_text(x, y, buf, k == n ? HOT : FG);
    y += FW_CHAR_H + 3;
  }
  y += FW_CHAR_H;
  fw_text(x, y, "4, 5 and 6 in a row all start in the", DIM);
  y += FW_CHAR_H + 3;
  fw_text(x, y, "999999 at 763, the Feynman point", DIM);
  y += 2 * FW_CHAR_H;
  fw_text(x, y, "positions count the 3 as 1", DIM);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (r <= 0) return r;
  if (n + step < 2 || n + step > 6) return 0;
  n += step;
  return 1;
}

int main(int argc, char **argv)
{
  int k;
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 2 || n > 6) { fprintf(stderr, "usage: fact57x [N]   (N from 2 to 6)\n"); return 2; }
  }
  if (pg_init()) { fprintf(stderr, "fact57x: out of memory\n"); return 1; }
  for (k = 2; k <= 6; k++) run[k] = pi_firstrun(pg, PG_MAX, k);
  pi_firstrep(pg, PG_MAX, 2, &ra, &rb);
  if (fx_open("fact57x", "twentysix fact 57: the first doubled digit of pi ends at position 26")) return 1;
  fw_run(draw, key);
  return 0;
}
