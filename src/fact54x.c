/* fact54x.c - fact 54 of doc/facts.txt, in an X window.
 *
 *   Of the first 100 primes, 26 end in 3: more than end in 1, 7 or 9,
 *   which have 24 each.
 *
 *   ./fact54x       the first 100 primes in a 10 x 10 grid, coloured by
 *                   last digit, beside a bar for each digit
 *   ./fact54x N     the first 10 x N primes instead (1 to 40)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 40
#define LIM 3000

static int pr[10 * MAXN], n = 10;

static unsigned colour(int d, int fg)
{
  switch (d) {
  case 1: return fg ? BLUEFG : BLUE;
  case 3: return fg ? DARK : HOT;
  case 7: return fg ? GREENFG : GREEN;
  case 9: return fg ? PURPLE : 0x553366;
  }
  return fg ? DIM : CELL;
}

static void draw(int w, int h)
{
  int top, rows = n, cnt[10] = { 0 }, i, x, y, cw, ch, gw, mx = 0, bx, bw;
  static const int d[4] = { 1, 3, 7, 9 };
  char buf[200];

  for (i = 0; i < 10 * n; i++) cnt[pr[i] % 10]++;
  if (n == 10) snprintf(buf, sizeof buf, "fact 54: of the first 100 primes, 26 end in 3, more than end in "
                        "1, 7 or 9 (24 each)");
  else snprintf(buf, sizeof buf, "the first %d primes: %d end in 1, %d in 3, %d in 7, %d in 9", 10 * n,
                cnt[1], cnt[3], cnt[7], cnt[9]);
  top = fx_head(w, h, buf, "left/right: ten primes fewer or more   escape or q: quit");
  gw = w * 58 / 100;
  cw = (gw - MARGIN) / 10;
  ch = (h - top - MARGIN) / rows;
  if (ch > 4 * FW_CHAR_H) ch = 4 * FW_CHAR_H;
  if (ch < 2) ch = 2;
  for (i = 0; i < 10 * n; i++) {
    x = MARGIN + i % 10 * cw;
    y = top + i / 10 * ch;
    fw_fill(x + 1, y + 1, cw - 2, ch - (ch > 6 ? 2 : 0), colour(pr[i] % 10, 0));
    if (ch >= FW_CHAR_H + 2) {
      snprintf(buf, sizeof buf, "%d", pr[i]);
      fx_ctext(x, y + (ch - FW_CHAR_H) / 2, cw, buf, pr[i] % 10 == 3 ? DARK : FG);
    }
  }
  /* bars */
  for (i = 0; i < 4; i++) if (cnt[d[i]] > mx) mx = cnt[d[i]];
  bx = gw + 30;
  bw = (w - MARGIN - bx) / 4;
  {
    int base = h - 4 * FW_CHAR_H, bh = base - top - 3 * FW_CHAR_H;
    for (i = 0; i < 4; i++) {
      int b = cnt[d[i]] * bh / mx;
      x = bx + i * bw;
      fw_fill(x + 6, base - b, bw - 12, b, colour(d[i], 0));
      snprintf(buf, sizeof buf, "%d", cnt[d[i]]);
      fx_ctext(x, base - b - FW_CHAR_H - 6, bw, buf, d[i] == 3 ? HOT : FG);
      snprintf(buf, sizeof buf, "ends in %d", d[i]);
      fx_ctext(x, base + 6, bw, buf, DIM);
    }
    fw_fill(bx, base, 4 * bw, 1, DIM);
    snprintf(buf, sizeof buf, "+ the primes 2 and 5;  a quarter would be %.1f", (10 * n - 2) / 4.0);
    fw_text(bx, base + 2 * FW_CHAR_H + 6, buf, DIM);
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
  static unsigned char comp[LIM + 1];
  int i, j, k = 0;
  for (i = 2; i <= LIM && k < 10 * MAXN; i++) {
    if (comp[i]) continue;
    pr[k++] = i;
    for (j = i * i; j <= LIM; j += i) comp[j] = 1;
  }
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact54x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact54x", "twentysix fact 54: 26 of the first 100 primes end in 3")) return 1;
  fw_run(draw, key);
  return 0;
}
