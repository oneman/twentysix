/* fact61x.c - fact 61 of doc/facts.txt, in an X window.
 *
 *   The first and second 26 in pi start at positions 7 and 22 (fact 56),
 *   and 22/7 is the first approximation of pi after 3 itself.
 *
 *   ./fact61x       the digits of pi in a strip, up to the second 26, and
 *                   under it a wheel 7 digits across that rolls along the
 *                   strip: one turn takes it 7 x pi = 21.99 digits, to the
 *                   end of position 22; below, the pairs of digits whose
 *                   positions come closest to pi
 *   ./fact61x N     the same for the pair that is Nth closest (1 to 100)
 *
 * Left and right (or - and +) change N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"
#include "piratio.h"

static int n = 1;

static void draw(int w, int h)
{
  const pr_pair *p = &pr[n - 1];
  int top, x0, y, k, i, sh, ground, r, r0, xe, xb, c, lx, ly, px = 0, py = 0;
  double u, roll = p->a * PR_PI, span;
  char buf[200];

  top = fx_head(w, h, "fact 61: the first and second 26 in pi start at positions 7 and 22, and 22/7 is the first "
                "approximation of pi after 3",
                "left / right: the pair next closest to pi; escape or q: quit");

  /* u pixels to a digit, so that the strip and the wheel both fit */
  span = p->a / 2.0 + (roll > p->b ? roll : p->b) + (p->a / 2.0 > 2 ? p->a / 2.0 : 2);
  u = (w - 2 * MARGIN) / span;
  if (u * p->a > h * 42 / 100) u = h * 42 / 100.0 / p->a;
  if (u > 66) u = 66;
  x0 = MARGIN + (int)(u * p->a / 2);

  /* the strip, positions 1 to b + 1 */
  sh = 72;
  y = top + FW_CHAR_H + 8;
  for (k = 1; k <= p->b + 1; k++) {
    int cx = x0 + (int)(u * (k - 1)), cw = x0 + (int)(u * k) - cx;
    int hot = k == p->a || k == p->a + 1 || k == p->b || k == p->b + 1;
    fw_fill(cx, y, cw > 4 ? cw - 1 : cw < 2 && hot ? 2 : cw, sh, hot ? HOT : ONE);
    if (cw >= FW_CHAR_W + 2) {
      int s = cw >= 40 ? 4 : cw >= 28 ? 3 : 2;
      buf[0] = '0' + pr_dig[k];
      buf[1] = 0;
      fx_big(cx + (cw - FONT_W * s) / 2, y + (sh - FONT_H * s) / 2, s, buf, hot ? DARK : FG);
    }
  }
  snprintf(buf, sizeof buf, "%d", p->a);
  fw_text(x0 + (int)(u * (p->a - 0.5)) - fw_textw(buf) / 2, top, buf, HOT);
  snprintf(buf, sizeof buf, "%d", p->b);
  fw_text(x0 + (int)(u * (p->b - 0.5)) - fw_textw(buf) / 2, top, buf, HOT);

  /* the wheel, a digits across, before and after one turn under the strip,
   * and the path of the point that starts at the top */
  r = (int)(u * p->a / 2);
  ground = y + sh + 14;
  r0 = ground + r;
  xe = x0 + (int)(u * roll + 0.5);
  xb = x0 + (int)(u * p->b + 0.5);
  fw_line(x0, ground, xe > xb ? xe : xb, ground, 2, DIM);
  for (i = 0; i <= 120; i++) {
    double t = 2 * PR_PI * i / 120;
    int cx = x0 + (int)(u * p->a / 2 * (t - sin(t)) + 0.5), cy = ground + (int)(r * (1 - cos(t)) + 0.5);
    if (i) fw_line(px, py, cx, cy, 2, BLUE);
    px = cx;
    py = cy;
  }
  fw_circle(x0, r0, r, 3, BLUEFG);
  fw_circle(xe, r0, r, 3, BLUEFG);
  fw_line(x0 - r, r0, x0 + r, r0, 3, HOT);
  fw_disc(x0, ground, 6, BLUEFG);
  fw_disc(xe, ground, 6, BLUEFG);
  fw_line(xb, y + sh, xb, ground + 10, 2, HOT);
  snprintf(buf, sizeof buf, "%d across", p->a);
  if (2 * r > fw_textw(buf) + 20) fx_ctext(x0 - r, r0 + 8, 2 * r, buf, HOT);
  snprintf(buf, sizeof buf, "one turn: %d x pi = %.3f", p->a, roll);
  k = fw_textw(buf);
  c = (x0 + xe) / 2;                    /* between the wheels, or under small ones */
  y = r0 - FW_CHAR_H - 4;
  if (xe - x0 - 2 * r < k + 40) { c = w / 2; y = ground + 2 * r + 30; }
  fw_text(c - k / 2, y, buf, BLUEFG);
  snprintf(buf, sizeof buf, "the second %02d: %d", p->v, p->b);
  fw_text(c - fw_textw(buf) / 2, y + FW_CHAR_H + 8, buf, HOT);

  /* the numbers, and the closest pairs */
  y = r0 + r + 28;
  if (y < h - MARGIN - 9 * FW_LINE - 20) y = h - MARGIN - 9 * FW_LINE - 20;
  snprintf(buf, sizeof buf, "%d/%d = %.4f", p->b, p->a, p->ratio);
  fx_big(MARGIN, y, 5, buf, HOT);
  fx_big(MARGIN, y + 5 * FONT_H + 12, 5, "pi", BLUEFG);
  snprintf(buf, sizeof buf, "= %.4f", PR_PI);
  k = snprintf(NULL, 0, "%d/%d ", p->b, p->a);
  fx_big(MARGIN + k * FONT_W * 5, y + 5 * FONT_H + 12, 5, buf, BLUEFG);
  snprintf(buf, sizeof buf, "%02d is number %d of the 100 pairs, off by %.4f", p->v, n, p->off);
  fw_text(MARGIN, y + 10 * FONT_H + 40, buf, FG);
  fw_text(MARGIN, y + 10 * FONT_H + 40 + FW_LINE, "positions count the 3 as 1", DIM);

  lx = w * 54 / 100;
  ly = y;
  fw_text(lx, ly, "closest to pi   positions     ratio   off by", DIM);
  i = n <= 8 ? 0 : n - 8;
  for (k = 0; k < 8; k++, i++) {
    ly += FW_LINE;
    snprintf(buf, sizeof buf, "%3d.  %02d       %3d and %3d   %7.4f  %7.4f",
             i + 1, pr[i].v, pr[i].a, pr[i].b, pr[i].ratio, pr[i].off);
    fw_text(lx, ly, buf, i == n - 1 ? HOT : FG);
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (r <= 0) return r;
  if (n + step < 1 || n + step > 100) return 0;
  n += step;
  return 1;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > 100) { fprintf(stderr, "usage: fact61x [N]   (N from 1 to 100)\n"); return 2; }
  }
  if (pr_init()) { fprintf(stderr, "fact61x: out of memory\n"); return 1; }
  if (fx_open("fact61x", "twentysix fact 61: 26 is at 7 and 22 in pi, and 22/7")) return 1;
  fw_run(draw, key);
  return 0;
}
