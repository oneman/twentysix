/* fact06x.c - fact 6 of doc/facts.txt, in an X window.
 *
 *   26 = 5 + 6 + 7 + 8 is its only sum of two or more consecutive
 *   positive whole numbers.
 *
 *   ./fact06x       each such sum as a staircase of blocks, one column
 *                   per number (5, 6, 7, 8 for 26), with a second copy
 *                   turned upside down on top: together they make a
 *                   k x (first + last) rectangle, 4 x 13 = 52 = 2 x 26.
 *                   Beside it every run length k tried: k numbers from a
 *                   add up to N when a = (N - k(k - 1)/2) / k is whole
 *   ./fact06x N     the same for N (1 to 200)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 200
#define GAP 28

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff, HOT = 0xffb347,
       DARK = 0x14161a };

static int n = 26;
static int ks[64], as[64], nr;    /* the runs: ks[i] numbers from as[i] */

static int gcd(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a; }

static void runs(void)
{
  int k;
  nr = 0;
  for (k = 2; k * (k + 1) / 2 <= n; k++)
    if ((n - k * (k - 1) / 2) % k == 0) { ks[nr] = k; as[nr++] = (n - k * (k - 1) / 2) / k; }
}

static void ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = (int)strlen(s) * FW_CHAR_W;
  if (w >= tw + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
}

/* one staircase with its upside-down copy, bottom left at (x, base) */
static void stair(int x, int base, int u, int k, int a)
{
  int i, j, b = a + k - 1, pad = u >= 6 ? 1 : 0;
  unsigned on = n == 26 ? HOT : BLUE;
  char buf[64];
  for (i = 0; i < k; i++) {
    int cx = x + i * u, hgt = a + i;
    if (u >= 4)
      for (j = 0; j < a + b; j++) {
        int cy = base - (j + 1) * u;
        if (j < hgt) fw_fill(cx + pad, cy + pad, u - 2 * pad, u - 2 * pad, on);
        else if (u >= 8) fw_frame(cx + pad, cy + pad, u - 2 * pad, u - 2 * pad, 1, DIM);
        else fw_fill(cx + pad, cy + pad, u - 2 * pad, u - 2 * pad, CELL);
      }
    else {
      fw_fill(cx, base - hgt * u, u, hgt * u, on);
      fw_fill(cx, base - (a + b) * u, u, (a + b - hgt) * u, CELL);
    }
    snprintf(buf, sizeof buf, "%d", hgt);
    ctext(cx, base + 4, u, buf, n == 26 ? HOT : BLUEFG);
  }
  fw_frame(x - 1, base - (a + b) * u - 1, k * u + 2, (a + b) * u + 2, 1, FG);
  snprintf(buf, sizeof buf, "%d x %d", k, a + b);
  if (k * u >= (int)strlen(buf) * FW_CHAR_W + 2)
    ctext(x, base - (a + b) * u - FW_CHAR_H - 4, k * u, buf, FG);
}

/* the first sum's numbers laid end to end as n blocks */
static void flat(int x0, int y, int w, int u, int k, int a)
{
  int f = w / n, i, j, x;
  char buf[32];
  if (f > u) f = u;
  if (f > 30) f = 30;
  if (f < 1) f = 1;
  x = x0 + (w - n * f) / 2;
  fw_text(x0, y, "the same numbers laid end to end:", DIM);
  y += FW_CHAR_H + 6;
  for (i = 0; i < k; i++) {
    unsigned c = n == 26 ? (i % 2 ? 0xc98a2e : HOT) : (i % 2 ? 0x3f6aa8 : BLUE);
    int gw = (a + i) * f;
    fw_fill(x + 1, y, gw - 2, 20, c);
    for (j = 1; j < a + i && f >= 6; j++) fw_fill(x + j * f, y, 1, 20, BG);
    snprintf(buf, sizeof buf, "%d", a + i);
    ctext(x, y + 24, gw, buf, n == 26 ? HOT : BLUEFG);
    x += gw;
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), tablew = 46 * FW_CHAR_W, areaw, areah, u, i, x, y, k;
  int cols = 0, tall = 1;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  if (n == 26)
    fw_text(MARGIN, MARGIN, "fact 6: 26 = 5 + 6 + 7 + 8 is its only sum of two or more "
            "consecutive positive whole numbers", FG);
  else {
    snprintf(buf, sizeof buf, "%d has %d sum%s of two or more consecutive positive whole numbers",
             n, nr, nr == 1 ? "" : "s");
    fw_text(MARGIN, MARGIN, buf, FG);
  }
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: the number before or after   "
          "escape or q: quit", DIM);

  /* the staircases, all with the same block size */
  areaw = w - 3 * MARGIN - tablew;
  areah = h - top - MARGIN - 5 * (FW_CHAR_H + 6) - 60;
  for (i = 0; i < nr; i++) {
    cols += ks[i];
    if (2 * as[i] + ks[i] - 1 > tall) tall = 2 * as[i] + ks[i] - 1;
  }
  fw_text(MARGIN, top, "each sum as a staircase, and a copy upside down on top:", DIM);
  if (nr) {
    u = (areaw - GAP * (nr - 1)) / cols;
    if (u > (areah - 2 * FW_CHAR_H) / tall) u = (areah - 2 * FW_CHAR_H) / tall;
    if (u > 40) u = 40;
    if (u < 1) u = 1;
    x = MARGIN + (areaw - (cols * u + GAP * (nr - 1))) / 2;
    for (i = 0; i < nr; i++) {
      stair(x, top + FW_CHAR_H + 8 + FW_CHAR_H + 4 + tall * u, u, ks[i], as[i]);
      x += ks[i] * u + GAP;
    }
    y = top + 2 * FW_CHAR_H + 12 + tall * u + FW_CHAR_H + 20;
    flat(MARGIN, y, areaw, u, ks[0], as[0]);
    y += 64;
    for (i = 0; i < nr && i < 3; i++, y += FW_CHAR_H + 6) {
      int len = snprintf(buf, sizeof buf, "%d = ", n), j;
      for (j = 0; j < ks[i] && (ks[i] <= 8 || j < 3); j++)
        len += snprintf(buf + len, sizeof buf - len, j ? " + %d" : "%d", as[i] + j);
      if (ks[i] > 8) len += snprintf(buf + len, sizeof buf - len, " + ... + %d", as[i] + ks[i] - 1);
      snprintf(buf + len, sizeof buf - len, ", and two copies fill %d x (%d + %d) = %d = 2 x %d",
               ks[i], as[i], as[i] + ks[i] - 1, 2 * n, n);
      fw_text(MARGIN, y, buf, n == 26 ? HOT : FG);
    }
    if (nr > 3) {
      snprintf(buf, sizeof buf, "and %d more", nr - 3);
      fw_text(MARGIN, y, buf, DIM);
    }
  } else {
    for (k = n, i = 0; k % 2 == 0; k /= 2) i++;
    u = (areah + 60) / n > 20 ? 20 : (areah + 60) / n;
    for (k = 0; k < n; k++) fw_fill(MARGIN, top + FW_CHAR_H + 8 + k * u, 30, u - (u >= 4), BLUE);
    snprintf(buf, sizeof buf, "%d = 2^%d has no odd divisor above 1, so no such sum", n, i);
    fw_text(MARGIN + 44, top + FW_CHAR_H + 8, buf, FG);
  }

  /* every run length tried */
  x = w - MARGIN - tablew;
  y = top;
  fw_text(x, y, "k numbers from a: a = (N - k(k-1)/2) / k", DIM);
  y += FW_CHAR_H + 8;
  for (k = 2; k * (k + 1) / 2 <= n && y < h - MARGIN - FW_CHAR_H; k++, y += FW_CHAR_H + 5) {
    int r = n - k * (k - 1) / 2, ok = r % k == 0;
    if (ok) snprintf(buf, sizeof buf, "k = %2d: (%d - %d) / %d = %d, from %d to %d",
                     k, n, k * (k - 1) / 2, k, r / k, r / k, r / k + k - 1);
    else {
      int g = gcd(r % k, k);
      snprintf(buf, sizeof buf, "k = %2d: (%d - %d) / %d = %d %d/%d, no",
               k, n, k * (k - 1) / 2, k, r / k, r % k / g, k / g);
    }
    if (ok) fw_fill(x - 3, y - 2, (int)strlen(buf) * FW_CHAR_W + 6, FW_CHAR_H + 3, n == 26 ? HOT : BLUE);
    fw_text(x, y, buf, ok ? (n == 26 ? DARK : FG) : DIM);
  }
  snprintf(buf, sizeof buf, "k = %2d: %d > %d, too long", k, k * (k + 1) / 2, n);
  fw_text(x, y, buf, DIM);
  y += 2 * (FW_CHAR_H + 5);
  for (k = n, i = 0; k % 2 == 0; k /= 2) i++;
  snprintf(buf, sizeof buf, "odd divisors of %d above 1: %d", n, nr);
  fw_text(x, y, buf, GREENFG);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; runs(); return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; runs(); return 1; }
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
      fprintf(stderr, "usage: fact06x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  runs();
  if (fw_open("twentysix fact 6: 26 = 5 + 6 + 7 + 8", 1000, 640)) {
    fputs("fact06x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
