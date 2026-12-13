/* fact45x.c - fact 45 of doc/facts.txt, in an X window.
 *
 *   26, then k zeros, then 3 is prime for k = 0, 2, 3, 5, 14, 26, 74,
 *   101, 110 and 114, and for no other k up to 199.
 *
 *   ./fact45x       k from 0 to 199 as cells in rows of 20: orange for a
 *                   prime, grey for a number with a factor below 2000,
 *                   dark for one that fails Miller-Rabin with no small
 *                   factor; and the number for k = 26 written out
 *   ./fact45x N     the number for k = N written out (0 to 199)
 *
 * Left and right (or - and +) step k; escape or q quits. The tests are
 * the same as fact45's (bigmr.h) and take a moment at the start.
 */
#include <stdio.h>
#include <stdlib.h>

#include "bigmr.h"
#include "factwin.h"
#include "factx.h"

#define MAXK 199
#define PER 20

static const uint32_t BASES[13] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41 };
static uint32_t small[MAXK + 1];        /* smallest factor below 2000, 0 if none */
static int isprime[MAXK + 1];
static int n = 26;

static void test(int k)
{
  big a;
  uint32_t p;
  int i;
  big_set(&a, 26, 1);
  for (i = 0; i <= k; i++) big_muladd(&a, 10, 0);
  big_muladd(&a, 1, 3);
  for (p = 7; p < 2000; p += 2)
    if (big_mod(&a, p) == 0) {
      if (a.n == 1 && a.v[0] == p) { isprime[k] = 1; return; }
      small[k] = p;
      return;
    }
  isprime[k] = big_mr(&a, BASES, 13);
}

static void draw(int w, int h)
{
  int top, u, k, x, y, i, cols, len;
  char buf[260];

  top = fx_head(w, h, "fact 45: 26, k zeros, 3 is prime for k = 0, 2, 3, 5, 14, 26, 74, 101, 110 "
                "and 114, and no other k up to 199",
                "left / right: k; escape or q: quit");
  u = (w - 2 * MARGIN) / PER;
  if (u > (h - top - 9 * FW_CHAR_H) / 10) u = (h - top - 9 * FW_CHAR_H) / 10;
  x = (w - PER * u) / 2;
  for (k = 0; k <= MAXK; k++) {
    int cx = x + k % PER * u, cy = top + k / PER * u;
    unsigned c = isprime[k] ? HOT : small[k] ? CELL : ONE;
    fw_fill(cx + 1, cy + 1, u - 2, u - 2, c);
    if (k == n) fw_frame(cx, cy, u, u, 2, k == 26 ? PURPLE : FG);
    snprintf(buf, sizeof buf, "%d", k);
    fx_ctext(cx, cy + (u - FW_CHAR_H) / 2, u, buf, isprime[k] ? BG : small[k] ? DIM : 0x3a3f48);
  }
  y = top + 10 * u + 12;

  /* the number for k = n, 100 digits a line */
  snprintf(buf, sizeof buf, "k = %d: 26, %d zero%s, 3, %d digits:", n, n, n == 1 ? "" : "s", n + 3);
  fw_text(MARGIN, y, buf, FG);
  y += FW_CHAR_H + 6;
  cols = (w - 2 * MARGIN) / FW_CHAR_W;
  if (cols > 100) cols = 100;
  len = n + 3;
  for (i = 0; i < len; i += cols) {
    int j, m = len - i < cols ? len - i : cols;
    for (j = 0; j < m; j++) {
      int d = i + j;
      buf[j] = d == 0 ? '2' : d == 1 ? '6' : d == len - 1 ? '3' : '0';
    }
    buf[m] = 0;
    fw_text(MARGIN, y, buf, isprime[n] ? HOT : FG);
    y += FW_CHAR_H + 2;
  }
  y += 6;
  if (isprime[n])
    snprintf(buf, sizeof buf, n <= 22 ? "prime: passes Miller-Rabin to the bases 2 to 41, a proof below 3.3 x 10^24"
                                      : "prime (probable): passes Miller-Rabin to the bases 2 to 41");
  else if (small[n])
    snprintf(buf, sizeof buf, "not prime: %u divides it", small[n]);
  else
    snprintf(buf, sizeof buf, "not prime: no factor below 2000, but it fails Miller-Rabin");
  fw_text(MARGIN, y, buf, isprime[n] ? HOT : DIM);
  y += FW_CHAR_H + 6;
  fw_text(MARGIN, y, "the digits add up to 2 + 6 + 3 = 11 and the last is 3, so 2, 3 and 5 never divide it", DIM);
  y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "cells: orange prime, grey with a factor below 2000, dark failing Miller-Rabin", DIM);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 0 && n + step <= MAXK) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  int k;
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 0 || n > MAXK) { fprintf(stderr, "usage: fact45x [N]   (k = N, 0 to %d)\n", MAXK); return 2; }
  }
  for (k = 0; k <= MAXK; k++) test(k);
  if (fx_open("fact45x", "twentysix fact 45: 26, zeros, 3")) return 1;
  fw_run(draw, key);
  return 0;
}
