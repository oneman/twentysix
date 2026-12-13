/* fact38x.c - fact 38 of doc/facts.txt, in an X window.
 *
 *   A regular 26-gon cannot be drawn with compass and straightedge.
 *
 *   ./fact38x       the regular 26-gon (drawn here by computing its
 *                   corners, which compass and straightedge cannot do),
 *                   and the n from 3 to 70 in two colours: green for
 *                   those that can be constructed, a power of 2 times
 *                   distinct Fermat primes 3, 5, 17, 257, 65537
 *   ./fact38x N     the regular N-gon instead (3 to 70)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 70

static int n = 26;

static int phi(int v) { int r = v, p; for (p = 2; p * p <= v; p++) if (v % p == 0) { while (v % p == 0) v /= p; r -= r / p; } if (v > 1) r -= r / v; return r; }
static int can(int v) { int f = phi(v); return !(f & (f - 1)); }

static void draw(int w, int h)
{
  int top, R, cx, cy, i, x, y, f = phi(n);
  int pts[2 * MAXN];
  char buf[200];

  if (n == 26) snprintf(buf, sizeof buf, "fact 38: a regular 26-gon cannot be drawn with compass and straightedge");
  else snprintf(buf, sizeof buf, "a regular %d-gon %s be drawn with compass and straightedge", n, can(n) ? "can" : "cannot");
  top = fx_head(w, h, buf, "left/right: the polygon before or after   escape or q: quit");
  R = (h - top - 2 * MARGIN) / 2;
  if (R > w / 4) R = w / 4;
  cx = MARGIN + R + 10;
  cy = top + R;
  for (i = 0; i < n; i++) {
    double t = 2 * PI * i / n - PI / 2;
    pts[2 * i] = cx + (int)lround(R * cos(t));
    pts[2 * i + 1] = cy + (int)lround(R * sin(t));
  }
  fw_poly(pts, n, can(n) ? GREEN : BROWN);
  for (i = 0; i < n; i++)
    fw_line(pts[2 * i], pts[2 * i + 1], pts[2 * ((i + 1) % n)], pts[2 * ((i + 1) % n) + 1], 2,
            can(n) ? GREENFG : HOT);

  x = cx + R + 50;
  y = top;
  {
    int odd = n, len;
    while (odd % 2 == 0) odd /= 2;
    len = snprintf(buf, sizeof buf, "%d = 2^%d x %d", n, (int)lround(log2((double)n / odd)), odd);
    (void)len;
  }
  fw_text(x, y, buf, FG);
  y += FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "phi(%d) = %d, %sa power of 2", n, f, f & (f - 1) ? "not " : "");
  fw_text(x, y, buf, can(n) ? GREENFG : HOT);
  y += FW_CHAR_H + 6;
  if (n == 26) {
    fw_text(x, y, "13 is a prime but not a Fermat prime:", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "13 - 1 = 12 is not a power of 2", FG); y += FW_CHAR_H + 4;
  }
  y += 2 * FW_CHAR_H;
  fw_text(x, y, "which n-gons can be constructed (green):", DIM);
  y += FW_CHAR_H + 8;
  {
    int cw = (w - x - MARGIN) / 10, ch = FW_CHAR_H + 10, k;
    for (k = 3; k <= MAXN; k++) {
      int col = (k - 3) % 10, rw = (k - 3) / 10;
      unsigned bg = can(k) ? GREEN : CELL;
      if (k == n) bg = can(k) ? GREENFG : HOT;
      fw_fill(x + col * cw + 1, y + rw * ch, cw - 2, ch - 2, bg);
      snprintf(buf, sizeof buf, "%d", k);
      fx_ctext(x + col * cw, y + rw * ch + 4, cw, buf, k == n ? DARK : FG);
    }
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 3 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 3 || n > MAXN) { fprintf(stderr, "usage: fact38x [N]   (N from 3 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact38x", "twentysix fact 38: the 26-gon")) return 1;
  fw_run(draw, key);
  return 0;
}
