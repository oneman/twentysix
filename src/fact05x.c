/* fact05x.c - fact 5 of doc/facts.txt, in an X window.
 *
 *   26 = 2 x 13 has the divisors 1, 2, 13 and 26: sigma(26) = 42 < 52,
 *   so 26 is deficient; its aliquot sum is 16; phi(26) = 12.
 *
 *   ./fact05x       26 dots laid out as every rectangle they make, one
 *                   for each divisor pair (1 x 26, 2 x 13); under that
 *                   26 as a bar beside its proper divisors 1 + 2 + 13 =
 *                   16 laid end to end, which fall 10 short; and the
 *                   numbers 1 to 26 with the 12 coprime to 26 lit
 *   ./fact05x N     the same for N (1 to 120)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 120

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       HOT = 0xffb347, DARK = 0x14161a };

static int n = 26;

static int gcd(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a; }

static void ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  if (w >= tw + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
}

/* lay the rectangles d x n/d (d <= n/d) left to right, wrapping, with dots
 * of size s; returns the height used, or draws them when draw is set */
static int rects(int x0, int y0, int w, int s, int draw)
{
  int d, x = x0, y = y0, rowh = 0, gap = 3 * FW_CHAR_W;
  char buf[32];
  for (d = 1; d * d <= n; d++) {
    int c = n / d, rw, rh;
    if (n % d) continue;
    rw = c * s; rh = d * s + FW_CHAR_H + 4;
    snprintf(buf, sizeof buf, "%d x %d", d, c);
    if (rw < fw_textw(buf)) rw = fw_textw(buf);
    if (rw > w) return 1 << 20;     /* too wide at this size */
    if (x > x0 && x + rw > x0 + w) { x = x0; y += rowh + 10; rowh = 0; }
    if (draw) {
      int i, j, r = s / 2 - (s > 6 ? 1 : 0);
      fw_text(x, y, buf, n == 26 ? HOT : FG);
      for (i = 0; i < d; i++)
        for (j = 0; j < c; j++) {
          int cx = x + j * s + s / 2, cy = y + FW_CHAR_H + 4 + i * s + s / 2;
          if (r >= 2) fw_disc(cx, cy, r, BLUEFG);
          else fw_fill(cx - s / 2, cy - s / 2, s > 1 ? s - 1 : 1, s > 1 ? s - 1 : 1, BLUEFG);
        }
    }
    if (rh > rowh) rowh = rh;
    x += rw + gap;
  }
  return y + rowh - y0;
}

static void draw(int w, int h)
{
  enum { BAR = FW_CHAR_H + 8 };
  int div[64], nd = 0, d, s, y, x, unit, i, sum = 0, cols, rows, cell, phi = 0, room, top, spare, gap;
  char buf[200];

  for (d = 1; d < n; d++)
    if (n % d == 0) { div[nd++] = d; sum += d; }
  fw_fill(0, 0, w, h, BG);
  if (n == 26)
    top = MARGIN + fw_wrap(MARGIN, MARGIN, w - 2 * MARGIN, "fact 5: 26 = 2 x 13 has the divisors 1, 2, 13 and 26: "
            "sigma(26) = 42 < 52, so 26 is deficient; its aliquot sum is 16; phi(26) = 12", FG);
  else {
    for (i = 1; i <= n; i++) phi += gcd(i, n) == 1;
    snprintf(buf, sizeof buf, "%d: sigma(%d) = %d, aliquot sum %d, so %d is %s; phi(%d) = %d",
             n, n, sum + n, sum, n, sum < n ? "deficient" : sum == n ? "perfect" : "abundant",
             n, phi);
    top = MARGIN + fw_wrap(MARGIN, MARGIN, w - 2 * MARGIN, buf, FG);
  }
  fw_text(MARGIN, top, "left/right: the number before or after   "
          "escape or q: quit", DIM);

  /* 1: the rectangles */
  top += 2 * FW_LINE;
  room = (h - top - MARGIN) * 9 / 20;
  snprintf(buf, sizeof buf, "%d dots make a rectangle for each pair of divisors:", n);
  fw_text(MARGIN, top, buf, DIM);
  top += FW_CHAR_H + 8;
  for (s = 40; s > 1 && rects(MARGIN, top, w - 2 * MARGIN, s, 0) > room - FW_CHAR_H - 8; s--) ;
  rects(MARGIN, top, w - 2 * MARGIN, s, 1);
  top += rects(MARGIN, top, w - 2 * MARGIN, s, 0);

  /* share the height left over between the gaps above panels 2 and 3 */
  cols = n <= 30 ? n : 30;
  rows = (n + cols - 1) / cols;
  cell = (w - 2 * MARGIN) / (cols > 20 ? cols : 20);
  if (cell > 48) cell = 48;
  spare = h - MARGIN - top - (3 * FW_CHAR_H + 72) - (FW_CHAR_H + 8 + rows * cell);
  if (spare < 40) {
    cell -= (40 - spare + rows - 1) / rows;
    if (cell < 3) cell = 3;
    spare = 40;
  }
  gap = spare / 2 > 80 ? 80 : spare / 2;

  /* 2: n against the sum of its proper divisors */
  y = top + gap;
  fw_text(MARGIN, y, "the proper divisors laid end to end, against the number itself:", DIM);
  y += FW_CHAR_H + 8;
  x = MARGIN + 16 * FW_CHAR_W;
  unit = (w - MARGIN - x) / (sum > n ? sum : n);
  if (unit < 1) unit = 1;
  snprintf(buf, sizeof buf, "%d", n);
  fw_text(MARGIN, y + 4, "the number", FG);
  fw_fill(x, y, n * unit, BAR, n == 26 ? HOT : BLUE);
  ctext(x, y + 4, n * unit, buf, n == 26 ? DARK : FG);
  y += BAR + 8;
  fw_text(MARGIN, y + 4, "its divisors", FG);
  for (i = 0, d = x; i < nd; i++) {
    fw_fill(d, y, div[i] * unit, BAR, i % 2 ? 0x3d8a52 : GREEN);
    snprintf(buf, sizeof buf, "%d", div[i]);
    ctext(d, y + 4, div[i] * unit, buf, FG);
    d += div[i] * unit;
  }
  if (sum < n) {
    fw_frame(d, y, (n - sum) * unit, BAR, 1, DIM);
    snprintf(buf, sizeof buf, "%d short", n - sum);
    ctext(d, y + 4, (n - sum) * unit, buf, DIM);
  }
  fw_fill(x + n * unit - 1, y - BAR - 12, 2, 2 * BAR + 16, FG);   /* where n ends */
  y += BAR + 8;
  {
    int len = 0;
    for (i = 0; i < nd && nd <= 12; i++)
      len += snprintf(buf + len, sizeof buf - len, i ? " + %d" : "%d", div[i]);
    snprintf(buf + len, sizeof buf - len, "%s = %d, the aliquot sum, so %d is %s "
             "(sigma(%d) = %d %s 2 x %d = %d)", nd > 12 ? "their sum" : "", sum, n,
             sum < n ? "deficient" : sum == n ? "perfect" : "abundant",
             n, sum + n, sum < n ? "<" : sum == n ? "=" : ">", n, 2 * n);
  }
  fw_text(x, y, buf, n == 26 ? HOT : FG);

  /* 3: the coprimes */
  y += FW_CHAR_H + gap;
  for (i = 1, phi = 0; i <= n; i++) phi += gcd(i, n) == 1;
  snprintf(buf, sizeof buf, "the numbers 1 to %d, lit if they have no factor in common with "
           "%d: phi(%d) = %d of them", n, n, n, phi);
  fw_text(MARGIN, y, buf, DIM);
  y += FW_CHAR_H + 8;
  for (i = 1; i <= n; i++) {
    int cx = MARGIN + (i - 1) % cols * cell, cy = y + (i - 1) / cols * cell, pad = cell > 8 ? 2 : 0;
    int co = gcd(i, n) == 1;
    fw_fill(cx + pad, cy + pad, cell - 2 * pad, cell - 2 * pad, co ? GREEN : CELL);
    snprintf(buf, sizeof buf, "%d", i);
    if (cell >= FW_CHAR_H + 4) ctext(cx, cy + (cell - FW_CHAR_H) / 2, cell, buf, co ? FG : DIM);
  }
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact05x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  if (fw_open("twentysix fact 5: the divisors of 26", FW_W, FW_H)) {
    fputs("fact05x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
