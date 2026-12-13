/* fact53x.c - fact 53 of doc/facts.txt, in an X window.
 *
 *   n x reverse(n) + 1 is prime for 24, 25 and 26, the first three
 *   numbers in a row that do this.
 *
 *   ./fact53x       the numbers 1 to 100 as tiles, lit where n x
 *                   reverse(n) + 1 is prime, the run 24 25 26 marked,
 *                   and n = 26 worked out: 26 x 62 + 1 = 1613
 *   ./fact53x N     work out n = N instead (1 to 100)
 *
 * Left and right (or - and +) step n; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define LAST 100

static int n = 26, ok[LAST + 3];

static int rev(int v) { int r = 0; for (; v; v /= 10) r = r * 10 + v % 10; return r; }

static int isprime(long v)
{
  long p;
  if (v < 2) return 0;
  for (p = 2; p * p <= v; p++) if (v % p == 0) return 0;
  return 1;
}

static void draw(int w, int h)
{
  int top, cols = 20, cw, ch, v, x, y, sc, inrun;
  long val = (long)n * rev(n) + 1;
  char buf[200], a[16], b[16], c[24];

  if (n >= 24 && n <= 26) snprintf(buf, sizeof buf, "fact 53: n x reverse(n) + 1 is prime for 24, 25 and 26, "
                                   "the first three in a row");
  else snprintf(buf, sizeof buf, "%d x %d + 1 = %ld, %s", n, rev(n), val, ok[n] ? "prime" : "not prime");
  top = fx_head(w, h, buf, "left/right: n before or after   escape or q: quit");
  cw = (w - 2 * MARGIN) / cols;
  ch = 2 * FW_CHAR_H + 4;
  for (v = 1; v <= LAST; v++) {
    inrun = ok[v] && ((v >= 3 && ok[v - 1] && ok[v - 2]) || (v >= 2 && ok[v - 1] && ok[v + 1]) || (ok[v + 1] && ok[v + 2]));
    x = MARGIN + (v - 1) % cols * cw;
    y = top + (v - 1) / cols * ch;
    fw_fill(x + 1, y + 1, cw - 2, ch - 2, inrun ? (v >= 24 && v <= 26 ? HOT : BROWN) : ok[v] ? GREEN : CELL);
    if (v == n) fw_frame(x, y, cw, ch, 2, FG);
    snprintf(buf, sizeof buf, "%d", v);
    fx_ctext(x, y + 2, cw, buf, v >= 24 && v <= 26 ? DARK : ok[v] ? FG : DIM);
    snprintf(buf, sizeof buf, "%ld", (long)v * rev(v) + 1);
    fx_ctext(x, y + FW_CHAR_H + 1, cw, buf, v >= 24 && v <= 26 ? DARK : ok[v] ? GREENFG : 0x4a4f58);
  }
  y = top + (LAST / cols) * ch + 10;
  fw_text(MARGIN, y, "green: n x reverse(n) + 1 is prime   orange: three or more in a row (24 25 26, "
          "then 61 62 63, 80 81 82)", DIM);

  /* the sum, big */
  snprintf(a, sizeof a, "%d", n);
  snprintf(b, sizeof b, "%d", rev(n));
  snprintf(c, sizeof c, "%ld", val);
  sc = (w - 2 * MARGIN) / ((int)(strlen(a) + strlen(b) + strlen(c) + 7) * 6);
  if (sc > 12) sc = 12;
  if (sc < 2) sc = 2;
  y += 3 * FW_CHAR_H;
  x = MARGIN + 10;
  {
    unsigned col = ok[n] ? HOT : DIM;
    x += fx_big(x, y, sc, a, FG) + 2 * sc;
    fw_line(x + sc, y + 2 * sc, x + 4 * sc, y + 5 * sc, sc / 2 + 1, DIM);
    fw_line(x + 4 * sc, y + 2 * sc, x + sc, y + 5 * sc, sc / 2 + 1, DIM);
    x += 7 * sc;
    x += fx_big(x, y, sc, b, FG) + 2 * sc;
    fw_fill(x + sc, y + 3 * sc + sc / 4, 4 * sc, sc / 2 + 1, DIM);
    fw_fill(x + 3 * sc - sc / 4, y + sc + sc / 2, sc / 2 + 1, 4 * sc, DIM);
    x += 7 * sc;
    x += fx_big(x, y, sc, "1", FG) + 2 * sc;
    fw_fill(x + sc, y + 2 * sc + sc / 2, 4 * sc, sc / 2 + 1, DIM);
    fw_fill(x + sc, y + 4 * sc, 4 * sc, sc / 2 + 1, DIM);
    x += 7 * sc;
    fx_big(x, y, sc, c, col);
    y += 9 * sc;
    fw_text(MARGIN + 10, y, ok[n] ? "prime" : "not prime", col);
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 1 && n + step <= LAST) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  int v;
  for (v = 1; v <= LAST + 2; v++) ok[v] = isprime((long)v * rev(v) + 1);
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > LAST) { fprintf(stderr, "usage: fact53x [N]   (N from 1 to %d)\n", LAST); return 2; }
  }
  if (fx_open("fact53x", "twentysix fact 53: 26 x 62 + 1 = 1613")) return 1;
  fw_run(draw, key);
  return 0;
}
