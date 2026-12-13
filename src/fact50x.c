/* fact50x.c - fact 50 of doc/facts.txt, in an X window.
 *
 *   There are no twin primes between 26^2 = 676 and 28^2 = 784, and 26 is
 *   the only n with none between n^2 and (n + 2)^2.
 *
 *   ./fact50x       the odd numbers from 677 to 783 as cells, the primes
 *                   green and any twin pair joined in orange (there are
 *                   none), over a bar for each n from 1 to 150 giving
 *                   its count of twin pairs: only 26 has no bar
 *   ./fact50x N     n = N instead (1 to 150)
 *
 * Left and right (or - and +) step n; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 150
#define LIM ((MAXN + 2) * (MAXN + 2) + 4)

static unsigned char comp[LIM + 1];
static int tw[MAXN + 1], n = 26;

static int twins(int k)
{
  int p, t = 0;
  for (p = k * k + 1; p + 2 < (k + 2) * (k + 2); p++) t += !comp[p] && !comp[p + 2];
  return t;
}

static void draw(int w, int h)
{
  int top, lo = n * n + 1, hi = (n + 2) * (n + 2) - 1, odd, cols, cw, rows, x, y, i, p, mx = 0, bh, bw, by;
  char buf[200];

  if (n == 26) snprintf(buf, sizeof buf, "fact 50: no twin primes between 26^2 = 676 and 28^2 = 784; "
                        "26 is the only n with none");
  else snprintf(buf, sizeof buf, "%d twin pair%s between %d^2 = %d and %d^2 = %d", tw[n],
                tw[n] == 1 ? "" : "s", n, n * n, n + 2, (n + 2) * (n + 2));
  top = fx_head(w, h, buf, "left/right: n before or after   escape or q: quit");

  /* the odd numbers between the squares */
  if (lo % 2 == 0) lo++;
  odd = (hi - lo) / 2 + 1;
  cols = 27;
  rows = (odd + cols - 1) / cols;
  cw = (w - 2 * MARGIN) / cols;
  {
    int ch = (h * 5 / 10 - top) / (rows > 2 ? rows : 2);
    if (ch > 2 * FW_CHAR_H + 6) ch = 2 * FW_CHAR_H + 6;
    for (i = 0; i < odd; i++) {
      int twin;
      p = lo + 2 * i;
      twin = !comp[p] && p + 2 <= hi && !comp[p + 2];
      x = MARGIN + i % cols * cw;
      y = top + i / cols * ch;
      fw_fill(x + 1, y + 1, cw - 2, ch - 2, comp[p] ? CELL : GREEN);
      if (twin || (p - 2 >= lo && !comp[p] && !comp[p - 2])) fw_fill(x + 1, y + 1, cw - 2, ch - 2, HOT);
      snprintf(buf, sizeof buf, "%d", p);
      fx_ctext(x, y + (ch - FW_CHAR_H) / 2, cw, buf, twin ? DARK : comp[p] ? DIM : FG);
    }
    y = top + rows * ch + 8;
  }
  fw_text(MARGIN, y, "odd numbers between the squares; primes green, twin primes orange", DIM);

  /* the bars */
  for (i = 1; i <= MAXN; i++) if (tw[i] > mx) mx = tw[i];
  by = h - MARGIN - FW_CHAR_H - 6;
  bh = by - (y + 3 * FW_CHAR_H);
  bw = (w - 2 * MARGIN) / MAXN;
  for (i = 1; i <= MAXN; i++) {
    int b = tw[i] * bh / mx;
    x = MARGIN + (i - 1) * bw;
    fw_fill(x, by - b, bw > 2 ? bw - 1 : bw, b, i == n ? HOT : BLUE);
    if (i == n) fw_fill(x, by + 2, bw, 3, HOT);
    if (i % 25 == 0 || i == 1) { snprintf(buf, sizeof buf, "%d", i); fw_text(x, by + 6, buf, DIM); }
  }
  fw_text(MARGIN, y + FW_CHAR_H + 6, "twin pairs between n^2 and (n+2)^2, n from 1 to 150: only 26 has none",
          FG);
  if (tw[26] == 0) {
    x = MARGIN + 25 * bw + bw / 2;
    fw_line(x, by - 4, x, by - 40, 2, HOT);
    fw_text(x + 6, by - 40, "26: none", HOT);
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
  int i, j;
  comp[0] = comp[1] = 1;
  for (i = 2; i * i <= LIM; i++) if (!comp[i]) for (j = i * i; j <= LIM; j += i) comp[j] = 1;
  for (i = 1; i <= MAXN; i++) tw[i] = twins(i);
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact50x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact50x", "twentysix fact 50: no twins between 676 and 784")) return 1;
  fw_run(draw, key);
  return 0;
}
