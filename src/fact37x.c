/* fact37x.c - fact 37 of doc/facts.txt, in an X window.
 *
 *   The 26th prime is 101.
 *
 *   ./fact37x       the numbers from 1 to 130 in rows of 10, the primes
 *                   green and numbered, the 26th, 101, lit up: 25 primes
 *                   fill the first ten rows and 101 opens the eleventh
 *   ./fact37x N     the Nth prime instead (1 to 400)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 400
#define LIM 3000

static unsigned char comp[LIM + 1];
static int idx[LIM + 1], pr[MAXN + 1], n = 26;

static void draw(int w, int h)
{
  int p = pr[n], cols, last, rows, cell, v, x, y, top, two;
  char buf[160];

  if (n == 26) snprintf(buf, sizeof buf, "fact 37: the 26th prime is 101");
  else snprintf(buf, sizeof buf, "prime number %d is %d", n, p);
  top = fx_head(w, h, buf, "left/right: the prime before or after   escape or q: quit");
  cols = p <= 200 ? 10 : 30;
  last = (p / cols + 3) * cols;
  rows = last / cols;
  cell = (h - top - 3 * FW_CHAR_H) / rows;
  if (cell > (w * 2 / 3 - MARGIN) / cols) cell = (w * 2 / 3 - MARGIN) / cols;
  if (cell < 3) cell = 3;
  two = cell >= 2 * FW_CHAR_H + 2;
  for (v = 1; v <= last; v++) {
    unsigned bg = v == 1 ? ONE : comp[v] ? CELL : v == p ? HOT : v < p ? GREEN : 0x22382a;
    x = MARGIN + (v - 1) % cols * cell;
    y = top + (v - 1) / cols * cell;
    fw_fill(x + 1, y + 1, cell - 2, cell - 2, bg);
    snprintf(buf, sizeof buf, "%d", v);
    fx_ctext(x, y + (two && !comp[v] && v > 1 ? cell / 2 - FW_CHAR_H : (cell - FW_CHAR_H) / 2), cell, buf,
             v == p ? DARK : comp[v] || v > p ? DIM : FG);
    if (two && !comp[v] && v > 1) {
      snprintf(buf, sizeof buf, "#%d", idx[v]);
      fx_ctext(x, y + cell / 2 + 1, cell, buf, v == p ? DARK : v < p ? GREENFG : DIM);
    }
  }
  x = MARGIN + cols * cell + 40;
  y = top + 10;
  snprintf(buf, sizeof buf, "%d primes up to %d", n, p);
  fw_text(x, y, buf, HOT);
  if (n == 26) {
    y += 2 * FW_CHAR_H;
    fw_text(x, y, "25 primes are below 100,", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "and 101 is the first one past it", FG); y += 2 * FW_CHAR_H;
    fw_text(x, y, "101 reads the same both ways,", FG); y += FW_CHAR_H + 4;
    fw_text(x, y, "and so does 26 in base 5: 101", FG);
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
  int i, j, k = 0;
  comp[0] = comp[1] = 1;
  for (i = 2; i <= LIM; i++) {
    if (comp[i]) continue;
    idx[i] = ++k;
    if (k <= MAXN) pr[k] = i;
    for (j = i * i; j <= LIM; j += i) comp[j] = 1;
  }
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact37x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact37x", "twentysix fact 37: the 26th prime")) return 1;
  fw_run(draw, key);
  return 0;
}
