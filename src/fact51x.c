/* fact51x.c - fact 51 of doc/facts.txt, in an X window.
 *
 *   26, the 10th semiprime, is below 29, the 10th prime; 10 is the first
 *   n where the nth semiprime is the smaller.
 *
 *   ./fact51x       the numbers 1 to 80 on a line, primes above and
 *                   semiprimes below, the nth of each joined: the first
 *                   nine lines lean one way, then 26 to 29 the other
 *   ./fact51x N     light up the Nth pair (1 to 22); the 11th, 33 > 31,
 *                   is the last where the prime is the smaller
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define LAST 80
#define MAXN 22

static int pr[LAST], sp[LAST], npr, nsp, n = 10;

static void draw(int w, int h)
{
  int top, i, u, yp, ys, yl, x;
  char buf[200];

  if (n == 10) snprintf(buf, sizeof buf, "fact 51: 26, the 10th semiprime, is below 29, the 10th prime: "
                        "the first time a semiprime is the smaller");
  else snprintf(buf, sizeof buf, "prime %d is %d, semiprime %d is %d", n, pr[n - 1], n, sp[n - 1]);
  top = fx_head(w, h, buf, "left/right: the pair before or after   escape or q: quit");
  u = (w - 2 * MARGIN) / LAST;
  yl = top + (h - top) * 45 / 100;
  yp = top + 4 * FW_CHAR_H;
  ys = h - 7 * FW_CHAR_H;
#define X(v) (MARGIN + ((v) - 1) * u + u / 2)
  /* the joining lines first */
  for (i = 0; i < npr && i < nsp && sp[i] <= LAST && pr[i] <= LAST; i++) {
    unsigned c = sp[i] < pr[i] ? HOT : BLUEFG;
    if (i + 1 != n) c = sp[i] < pr[i] ? 0x6b5230 : 0x34486a;
    fw_line(X(pr[i]), yp + 8, X(sp[i]), ys - 8, i + 1 == n ? 3 : 1, c);
  }
  /* the number line */
  fw_fill(MARGIN, yl, LAST * u, 2, DIM);
  for (i = 1; i <= LAST; i++) {
    x = X(i);
    if (i % 10 == 0 || i == 1 || i == 26 || i == 29) {
      snprintf(buf, sizeof buf, "%d", i);
      fw_fill(x, yl - 3, 1, 8, DIM);
      if (i != 30 || u >= 2 * FW_CHAR_W + 6)   /* 30 would run into 29 */
        fx_ctext(x - 20, yl + 8, 40, buf, i == 26 || i == 29 ? HOT : DIM);
    }
  }
  for (i = 0; i < npr && pr[i] <= LAST; i++) {
    int on = i + 1 == n;
    fw_disc(X(pr[i]), yp, on ? 9 : 6, on ? HOT : GREENFG);
    fw_line(X(pr[i]), yp + 8, X(pr[i]), yl - 4, 1, 0x2a3a2e);
    if (u >= 10 || on) { snprintf(buf, sizeof buf, "%d", pr[i]); fx_ctext(X(pr[i]) - 15, yp - FW_CHAR_H - 12 - (i % 2) * (FW_CHAR_H + 2), 30, buf, on ? HOT : FG); }
  }
  for (i = 0; i < nsp && sp[i] <= LAST; i++) {
    int on = i + 1 == n;
    fw_disc(X(sp[i]), ys, on ? 9 : 6, on ? HOT : PURPLE);
    fw_line(X(sp[i]), yl + 2 * FW_CHAR_H, X(sp[i]), ys - 8, 1, 0x3a2e44);
    if (u >= 10 || on) { snprintf(buf, sizeof buf, "%d", sp[i]); fx_ctext(X(sp[i]) - 15, ys + 14 + (i % 2) * (FW_CHAR_H + 2), 30, buf, on ? HOT : FG); }
  }
#undef X
  fw_text(MARGIN, yp - 3 * FW_CHAR_H - 16, "primes", GREENFG);
  fw_text(MARGIN, ys + 3 * FW_CHAR_H + 6, "semiprimes, p x q", PURPLE);
  snprintf(buf, sizeof buf, "#%d: prime %d, semiprime %d: the %s is smaller%s", n, pr[n - 1], sp[n - 1],
           sp[n - 1] < pr[n - 1] ? "semiprime" : "prime", n == 11 ? ", the last time it is" : "");
  fx_ctext(0, h - 2 * FW_CHAR_H, w, buf, sp[n - 1] < pr[n - 1] ? HOT : BLUEFG);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 1 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  int v, d, c, m;
  for (v = 2; v < 400; v++) {
    for (c = 0, m = v, d = 2; d * d <= m; d++) while (m % d == 0) { m /= d; c++; }
    if (m > 1) c++;
    if (c == 1 && npr < LAST) pr[npr++] = v;
    if (c == 2 && nsp < LAST) sp[nsp++] = v;
  }
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact51x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact51x", "twentysix fact 51: semiprime 26 below prime 29")) return 1;
  fw_run(draw, key);
  return 0;
}
