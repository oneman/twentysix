/* fact34x.c - fact 34 of doc/facts.txt, in an X window.
 *
 *   1/26 = 0.0384615 384615 ..., repeating the 6 digits 384615.
 *
 *   ./fact34x       the remainders of the long division of 1 by 26 on a
 *                   clock face of 0 to 25: each step multiplies by 10
 *                   and takes the remainder, 1 -> 10 -> 22 -> 12 -> 16 ->
 *                   4 -> 14 -> 10, and the arrows close into a loop of 6;
 *                   each arrow is labelled with the digit it writes
 *   ./fact34x N     the same for 1/N (2 to 60)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 60

static int n = 26;

static void draw(int w, int h)
{
  int top, R, cx, cy, i, r, seen[MAXN], order[MAXN + 2], steps = 0, pre, len, x, y;
  char buf[200], digits[MAXN + 2];

  for (i = 0; i < n; i++) seen[i] = -1;
  for (r = 1; r && seen[r] < 0; r = r * 10 % n) {
    seen[r] = steps;
    order[steps] = r;
    digits[steps++] = '0' + r * 10 / n;
  }
  digits[steps] = 0;
  pre = r ? seen[r] : steps;
  len = r ? steps - pre : 0;

  if (n == 26) snprintf(buf, sizeof buf, "fact 34: 1/26 = 0.0384615384615..., repeating the 6 digits 384615");
  else if (len) snprintf(buf, sizeof buf, "1/%d = 0.%.*s(%s), %d digit%s then %d repeating", n, pre,
                         digits, digits + pre, pre, pre == 1 ? "" : "s", len);
  else snprintf(buf, sizeof buf, "1/%d = 0.%s, it ends", n, digits);
  top = fx_head(w, h, buf, "left/right: 1/N for the N before or after   escape or q: quit");

  R = (h - top - 3 * MARGIN) / 2;
  if (R > w / 3) R = w / 3;
  cx = MARGIN + R + 30;
  cy = top + R + 20;
  fw_circle(cx, cy, R, 1, CELL);
  /* the steps as arrows round the clock */
  for (i = 0; i < steps; i++) {
    int a = order[i], b = i + 1 < steps ? order[i + 1] : r;
    double ta = 2 * PI * a / n - PI / 2, tb = 2 * PI * b / n - PI / 2;
    int x0 = cx + (int)(R * cos(ta)), y0 = cy + (int)(R * sin(ta));
    int x1 = cx + (int)(R * cos(tb)), y1 = cy + (int)(R * sin(tb));
    unsigned c = i >= pre ? HOT : BLUEFG;
    double dx = x1 - x0, dy = y1 - y0, l = sqrt(dx * dx + dy * dy);
    if (!b && !r) continue;
    if (i == steps - 1 && !r) break;
    fw_line(x0, y0, x1, y1, 2, c);
    if (l > 1) {   /* arrow head */
      int hx = x1 - (int)(14 * dx / l), hy = y1 - (int)(14 * dy / l);
      int p[6] = { x1 - (int)(8 * dx / l), y1 - (int)(8 * dy / l),
                   hx - (int)(5 * dy / l), hy + (int)(5 * dx / l),
                   hx + (int)(5 * dy / l), hy - (int)(5 * dx / l) };
      fw_poly(p, 3, c);
    }
    snprintf(buf, sizeof buf, "%c", digits[i]);
    fw_disc((x0 + x1) / 2, (y0 + y1) / 2, 8, BG);
    fx_ctext((x0 + x1) / 2 - 8, (y0 + y1) / 2 - FW_CHAR_H / 2, 16, buf, c);
  }
  for (i = 0; i < n; i++) {
    double t = 2 * PI * i / n - PI / 2;
    int px = cx + (int)(R * cos(t)), py = cy + (int)(R * sin(t));
    unsigned c = seen[i] < 0 ? CELL : seen[i] >= pre ? HOT : BLUE;
    fw_disc(px, py, 11, c);
    snprintf(buf, sizeof buf, "%d", i);
    fx_ctext(px - 11, py - FW_CHAR_H / 2, 22, buf, seen[i] >= pre && seen[i] >= 0 ? DARK : FG);
  }

  x = cx + R + 60;
  y = top + 10;
  fw_text(x, y, "remainder  x 10   digit   new remainder", DIM);
  for (i = 0; i < steps && y < h - 6 * FW_CHAR_H; i++) {
    y += FW_CHAR_H + 4;
    snprintf(buf, sizeof buf, "%9d  %4d   %5c   %13d", order[i], order[i] * 10, digits[i],
             order[i] * 10 % n);
    fw_text(x, y, buf, i >= pre ? HOT : FG);
  }
  y += 2 * FW_CHAR_H;
  if (len) {
    snprintf(buf, sizeof buf, "remainder %d comes back: the loop is %d long", r, len);
    fw_text(x, y, buf, HOT);
    y += FW_CHAR_H + 6;
  }
  if (n == 26) {
    fw_text(x, y, "26 = 2 x 13: the 2 gives the one digit 0 first,", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "and 10^6 = 1 (mod 13): 999999 = 13 x 76923", FG);
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 2 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 2 || n > MAXN) { fprintf(stderr, "usage: fact34x [N]   (N from 2 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact34x", "twentysix fact 34: 1/26")) return 1;
  fw_run(draw, key);
  return 0;
}
