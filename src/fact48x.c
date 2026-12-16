/* fact48x.c - fact 48 of doc/facts.txt, in an X window.
 *
 *   26 is 222 in base 3, the smallest number written as three equal
 *   prime digits in a prime base; next is 62 = 222 in base 5.
 *
 *   ./fact48x       26 as beads: two squares of 3 x 3, two rows of 3 and
 *                   two ones, then the same number as 26 beads in a row
 *   ./fact48x N     the Nth such number instead (1 to 40)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXK 40

static long v[400];
static int dd[400], bb[400], nk, cur;

/* a digit as written, 10 and up as letters */
static char dig(int d) { return d < 10 ? '0' + d : 'A' + d - 10; }

static int isprime(long n)
{
  long p;
  if (n < 2) return 0;
  for (p = 2; p * p <= n; p++) if (n % p == 0) return 0;
  return 1;
}

static void draw(int w, int h)
{
  int d = dd[cur], b = bb[cur], top, u, x, y, i, j, r, gap, ph;
  static const unsigned col[3] = { BLUE, GREEN, BROWN };
  static const unsigned fg[3] = { BLUEFG, GREENFG, HOT };
  char buf[200];

  if (v[cur] == 26) snprintf(buf, sizeof buf, "fact 48: 26 is 222 in base 3, the smallest number "
                             "written as three equal prime digits in a prime base");
  else snprintf(buf, sizeof buf, "%ld is %c%c%c in base %d", v[cur], dig(d), dig(d), dig(d), b);
  top = fx_head(w, h, buf, "left/right: the number before or after   escape or q: quit");

  /* the three places: d squares b x b, d rows of b, d ones */
  ph = h - top - 7 * FW_CHAR_H;
  u = ph / (b + 2);
  if (u > (w - 2 * MARGIN) / (2 * d * b + 4 * d + 3)) u = (w - 2 * MARGIN) / (2 * d * b + 4 * d + 3);
  if (u > 40) u = 40;
  if (u < 2) u = 2;
  r = u / 2 - (u > 6 ? 1 : 0);
  gap = u;
  x = MARGIN;
  y = top + FW_CHAR_H + 6;
  for (i = 0; i < 3; i++) {
    int place = i == 0 ? b * b : i == 1 ? b : 1, x0 = x, rowsn = i == 0 ? b : 1, colsn = i == 2 ? 1 : b;
    for (j = 0; j < d; j++) {
      int a, c;
      fw_fill(x - 2, y - 2, colsn * u + 4, rowsn * u + 4, col[i]);
      for (a = 0; a < rowsn; a++)
        for (c = 0; c < colsn; c++) fw_disc(x + c * u + u / 2, y + a * u + u / 2, r, fg[i]);
      x += colsn * u + gap;
    }
    snprintf(buf, sizeof buf, "%d x %d", d, place);
    fw_text(x0, y - FW_CHAR_H - 6, buf, fg[i]);
    x += gap;
  }
  y += (b + 1) * u;
  snprintf(buf, sizeof buf, "%c%c%c in base %d = %d x %d + %d x %d + %d x 1 = %ld", dig(d), dig(d), dig(d), b, d, b * b,
           d, b, d, v[cur]);
  fw_text(MARGIN, y, buf, FG);
  y += 2 * FW_CHAR_H;

  /* the list */
  fw_text(MARGIN, y, "three equal prime digits in a prime base:", DIM);
  y += FW_CHAR_H + 6;
  for (i = 0, x = MARGIN; i < nk && i < MAXK; i++) {
    int len;
    snprintf(buf, sizeof buf, "%ld=%c%c%c(%d)", v[i], dig(dd[i]), dig(dd[i]), dig(dd[i]), bb[i]);
    len = fw_textw(buf);
    if (x + len > w - MARGIN) { x = MARGIN; y += FW_CHAR_H + 6; }
    if (i == cur) fw_fill(x - 3, y - 2, len + 6, FW_CHAR_H + 4, HOT);
    fw_text(x, y, buf, i == cur ? DARK : i < 2 ? FG : DIM);
    x += len + 2 * FW_CHAR_W;
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && cur + step >= 0 && cur + step < MAXK) { cur += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  long b, d;
  int i, j;
  for (b = 3; b < 200; b++)
    if (isprime(b))
      for (d = 2; d < b; d++)
        if (isprime(d) && nk < 400) { v[nk] = d * (b * b + b + 1); dd[nk] = d; bb[nk] = b; nk++; }
  for (i = 1; i < nk; i++)
    for (j = i; j > 0 && v[j] < v[j - 1]; j--) {
      long t = v[j]; int td = dd[j], tb = bb[j];
      v[j] = v[j - 1]; dd[j] = dd[j - 1]; bb[j] = bb[j - 1];
      v[j - 1] = t; dd[j - 1] = td; bb[j - 1] = tb;
    }
  if (argc > 1) {
    cur = atoi(argv[1]) - 1;
    if (cur < 0 || cur >= MAXK) { fprintf(stderr, "usage: fact48x [N]   (N from 1 to %d)\n", MAXK); return 2; }
  }
  if (fx_open("fact48x", "twentysix fact 48: 26 = 222 in base 3")) return 1;
  fw_run(draw, key);
  return 0;
}
