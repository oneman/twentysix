/* fact56x.c - fact 56 of doc/facts.txt, in an X window.
 *
 *   26 is the first repeated pattern of digits in pi: in
 *   3.14159265358979323846264..., 26 is at positions 7-8 and again at
 *   22-23, and no other pair of digits comes round twice so soon.
 *
 *   ./fact56x       the first 40 digits of pi in rows, by position (the 3
 *                   is position 1), with the two 26s lit; beside them the
 *                   pairs before the second 26, all different, and the
 *                   first string of each length 1 to 5 to come round twice
 *   ./fact56x N     strings of N digits (1 to 5)
 *
 * Left and right (or - and +) change N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"
#include "pigrid.h"

static int n = 2, ra[6], rb[6];         /* the first repeat of length k is at ra[k] and rb[k] */
static unsigned col[PG_MAX + 1];

static void str(int at, int len, char *s)
{
  int k;
  for (k = 0; k < len; k++) s[k] = '0' + pg[at + k];
  s[len] = 0;
}

static void draw(int w, int h)
{
  int top, gw, shown, k, x, y, a = ra[n], b = rb[n];
  char buf[160], s[8], t[8];

  top = fx_head(w, h, "fact 56: 26 is the first repeated pattern of digits in pi: positions 7-8 and again 22-23",
                "left / right: the length of the string; escape or q: quit");
  shown = (b + n - 1 + 9) / 10 * 10;
  if (shown < 40) shown = 40;
  for (k = 1; k <= shown; k++)
    col[k] = (k >= a && k < a + n) || (k >= b && k < b + n) ? HOT : 0;
  gw = (w - 2 * MARGIN) * 60 / 100;
  y = top + pg_draw(MARGIN, top, gw, h - top - MARGIN - 4 * FW_CHAR_H, shown, col) + 10;
  str(a, n, s);
  snprintf(buf, sizeof buf, "%s at positions %d and %d (decimal places %d and %d)", s, a, b, a - 1, b - 1);
  fw_text(MARGIN + 5 * FW_CHAR_W + 6, y, buf, HOT);
  y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "the %d strings of %d starting at positions 1 to %d are all different", b - 1, n, b - 1);
  fw_text(MARGIN + 5 * FW_CHAR_W + 6, y, buf, DIM);

  /* the panel */
  x = MARGIN + gw + 30;
  y = top;
  if (n == 2) {
    fw_text(x, y, "the pairs, by where they start:", DIM);
    y += FW_CHAR_H + 6;
    for (k = 1; k <= 22; k++) {
      int cx = x + (k - 1) / 11 * 15 * FW_CHAR_W, cy = y + (k - 1) % 11 * (FW_CHAR_H + 3);
      str(k, 2, s);
      snprintf(buf, sizeof buf, "%2d  %s", k, s);
      fw_text(cx, cy, buf, k == 7 || k == 22 ? HOT : FG);
    }
    fw_text(x + 15 * FW_CHAR_W + 9 * FW_CHAR_W, y + 10 * (FW_CHAR_H + 3), "again", HOT);
    y += 11 * (FW_CHAR_H + 3) + 2 * FW_CHAR_H;
  } else {
    snprintf(buf, sizeof buf, "strings of %d: %d of them before %s comes again", n, b - 1, (str(a, n, s), s));
    fw_text(x, y, buf, DIM);
    y += 2 * FW_CHAR_H;
  }
  fw_text(x, y, "the first string of N digits to repeat:", DIM);
  y += FW_CHAR_H + 6;
  fw_text(x, y, " N   digits   positions", DIM);
  y += FW_CHAR_H + 4;
  for (k = 1; k <= 5; k++) {
    str(ra[k], k, t);
    snprintf(buf, sizeof buf, "%2d   %-6s   %3d and %3d", k, t, ra[k], rb[k]);
    fw_text(x, y, buf, k == n ? HOT : FG);
    y += FW_CHAR_H + 3;
  }
  y += FW_CHAR_H;
  fw_text(x, y, "positions count the 3 as 1", DIM);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (r <= 0) return r;
  if (n + step < 1 || n + step > 5) return 0;
  n += step;
  return 1;
}

int main(int argc, char **argv)
{
  int k;
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > 5) { fprintf(stderr, "usage: fact56x [N]   (N from 1 to 5)\n"); return 2; }
  }
  if (pg_init()) { fprintf(stderr, "fact56x: out of memory\n"); return 1; }
  for (k = 1; k <= 5; k++) pi_firstrep(pg, PG_MAX, k, &ra[k], &rb[k]);
  if (fx_open("fact56x", "twentysix fact 56: 26 is the first pair to repeat in pi")) return 1;
  fw_run(draw, key);
  return 0;
}
