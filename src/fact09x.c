/* fact09x.c - fact 9 of doc/facts.txt, in an X window.
 *
 *   26 is the smallest number that is not a palindrome but whose square
 *   is: 26^2 = 676.
 *
 *   ./fact09x       26^2 as a 26 x 26 square of 676 cells; beside it 26
 *                   and 676 in large digits, each digit tied by an arc
 *                   to its mirror image (green if they match): 2 and 6
 *                   do not, 6 and 6 do. Under that the squares of the
 *                   numbers around 26, and the numbers like 26 to 10^5
 *   ./fact09x N     the same for N (1 to 99999)
 *
 * Left and right (or - and +) step N by one, up and down jump to the
 * next or previous number like 26; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 99999
#define MAXS 32

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       HOT = 0xffb347, DARK = 0x14161a, OFF = 0x1d2026 };

typedef unsigned long long u64;

static long n = 26;
static long seq[MAXS];
static int nseq;

static u64 rev(u64 v) { u64 r = 0; for (; v; v /= 10) r = r * 10 + v % 10; return r; }
static int pal(u64 v) { return rev(v) == v; }
static int like26(long v) { return !pal((u64)v) && pal((u64)v * (u64)v); }

/* a seven-segment digit dw wide and dh high, strokes t thick */
static void digit(int x, int y, int dw, int dh, int t, int d, unsigned on)
{
  static const unsigned char mask[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07,
                                          0x7f, 0x6f };
  int m = mask[d], hh = dh / 2;
  unsigned c[7];
  int i;
  for (i = 0; i < 7; i++) c[i] = m >> i & 1 ? on : OFF;
  fw_fill(x + t, y, dw - 2 * t, t, c[0]);                   /* a */
  fw_fill(x + dw - t, y + t, t, hh - t, c[1]);              /* b */
  fw_fill(x + dw - t, y + hh + t / 2, t, hh - t, c[2]);     /* c */
  fw_fill(x + t, y + dh - t, dw - 2 * t, t, c[3]);          /* d */
  fw_fill(x, y + hh + t / 2, t, hh - t, c[4]);              /* e */
  fw_fill(x, y + t, t, hh - t, c[5]);                       /* f */
  fw_fill(x + t, y + hh - t / 2, dw - 2 * t, t, c[6]);      /* g */
}

/* a flat arc under the digits from x0 to x1 on line y, deep d */
static void tie(int x0, int x1, int y, int d, int t, unsigned rgb)
{
  double c = (x1 - x0) / 2.0, r = (c * c + (double)d * d) / (2.0 * d);
  int a = (int)(asin(c / r) * 180 / 3.14159265358979 + 0.5);
  fw_arc((x0 + x1) / 2, (int)(y + d - r + 0.5), (int)(r + 0.5), 270 - a, 270 + a, t, rgb);
}

/* v in big digits from (x, y), with arcs below between mirror digits;
 * returns the height used */
static int number(int x, int y, int w, int dh, u64 v, unsigned on, const char *what)
{
  char s[32];
  int len, i, dw, step, t, base, deep, y0 = y;
  len = snprintf(s, sizeof s, "%llu", v);
  dw = dh / 2;
  if ((dw * 3 / 2) * len > w) { dw = w * 2 / 3 / len; dh = 2 * dw; }
  step = dw * 3 / 2;
  t = dw / 6 > 2 ? dw / 6 : 2;
  deep = dh / 2;
  fw_text(x, y, what, DIM);
  y += FW_CHAR_H + 8;
  for (i = 0; i < len; i++) digit(x + i * step, y, dw, dh, t, s[i] - '0', on);
  base = y + dh + 6;
  for (i = 0; i < len / 2; i++) {
    int j = len - 1 - i, c0 = x + i * step + dw / 2, c1 = x + j * step + dw / 2;
    int d = deep * (len / 2 - i) / (len / 2), same = s[i] == s[j];
    if (d > (c1 - c0) / 2) d = (c1 - c0) / 2;
    tie(c0, c1, base, d, same ? 3 : 2, same ? GREENFG : DIM);
    if (!same) {      /* a cross on the arc where the two differ */
      int cx = (c0 + c1) / 2, cy = base + d;
      fw_line(cx - 6, cy - 6, cx + 6, cy + 6, 2, FG);
      fw_line(cx - 6, cy + 6, cx + 6, cy - 6, 2, FG);
    }
  }
  if (len % 2) fw_disc(x + len / 2 * step + dw / 2, base + 4, 3, GREENFG);
  return base + deep + 10 - y0;
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), bottom = 4 * (FW_CHAR_H + 6) + 10;
  int side = h - top - bottom, cell, x, y, i, rx, rw;
  u64 sq = (u64)n * (u64)n;
  int pn = pal((u64)n), ps = pal(sq);
  char buf[300];
  unsigned fill = n == 26 ? HOT : ps ? GREEN : BLUE;

  if (side > w * 2 / 5) side = w * 2 / 5;
  cell = side / n;
  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 9: 26 is the smallest number that is not a palindrome but "
          "whose square is: 26^2 = 676", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: the number before or after   "
          "up/down: the next or last number like 26   escape or q: quit", DIM);

  /* n^2 as an n x n square */
  snprintf(buf, sizeof buf, "%ld x %ld = %llu cells", n, n, sq);
  fw_text(MARGIN, top, buf, DIM);
  y = top + FW_CHAR_H + 6;
  if (cell >= 3) {
    fw_fill(MARGIN, y, n * cell, n * cell, fill);
    for (i = 1; i < n; i++) {
      unsigned line = i % 10 ? BG : DARK;
      fw_fill(MARGIN + i * cell, y, 1, n * cell, line);
      fw_fill(MARGIN, y + i * cell, n * cell, 1, line);
    }
  } else {
    long every = 10;
    while (every * side / n < 4) every *= 10;
    fw_fill(MARGIN, y, side, side, fill);
    for (i = 1; i * every < n; i++) {      /* a line every 10, 100, ... cells */
      int p = (int)((long)i * every * side / n);
      fw_fill(MARGIN + p, y, 1, side, BG);
      fw_fill(MARGIN, y + p, side, 1, BG);
    }
    snprintf(buf, sizeof buf, "(too many cells to draw: a line every %ld)", every);
    fw_text(MARGIN, y + side + 4, buf, DIM);
    cell = 0;
  }

  /* the digits */
  rx = MARGIN + (cell ? n * cell : side) + 40;
  rw = w - MARGIN - rx;
  y = top;
  snprintf(buf, sizeof buf, "%ld: %s", n, pn ? "a palindrome" : "not a palindrome");
  y += number(rx, y, rw, (h - top - bottom) / 4, (u64)n, n == 26 ? HOT : pn ? GREENFG : BLUEFG, buf);
  snprintf(buf, sizeof buf, "%ld^2 = %llu: %s", n, sq, ps ? "a palindrome" : "not a palindrome");
  number(rx, y + 10, rw, (h - top - bottom) / 4, sq, ps ? GREENFG : BLUEFG, buf);

  /* the squares around n */
  y = h - bottom + 4;
  fw_text(MARGIN, y, "the squares around it (palindromes in green):", DIM);
  y += FW_CHAR_H + 6;
  for (x = MARGIN, i = -4; i <= 4; i++) {
    long v = n + i;
    int len;
    if (v < 1 || v > MAXN) continue;
    len = snprintf(buf, sizeof buf, "%ld^2=%llu", v, (u64)v * (u64)v);
    if (x + len * FW_CHAR_W > w - MARGIN) break;
    if (v == n) fw_fill(x - 3, y - 2, len * FW_CHAR_W + 6, FW_CHAR_H + 3, v == 26 ? HOT : CELL);
    fw_text(x, y, buf, v == n && v == 26 ? DARK : pal((u64)v * (u64)v) ? GREENFG : v == n ? FG : DIM);
    x += (len + 3) * FW_CHAR_W;
  }
  y += FW_CHAR_H + 10;
  fw_text(MARGIN, y, "not palindromes, with palindrome squares, to 10^5:", DIM);
  y += FW_CHAR_H + 6;
  for (x = MARGIN, i = 0; i < nseq; i++) {
    int len = snprintf(buf, sizeof buf, "%ld^2=%llu", seq[i], (u64)seq[i] * (u64)seq[i]);
    if (x + len * FW_CHAR_W > w - MARGIN) break;
    if (seq[i] == n) fw_fill(x - 3, y - 2, len * FW_CHAR_W + 6, FW_CHAR_H + 3, n == 26 ? HOT : GREEN);
    fw_text(x, y, buf, seq[i] == n ? (n == 26 ? DARK : FG) : seq[i] == 26 ? HOT : FG);
    x += (len + 3) * FW_CHAR_W;
  }
}

static int key(int k)
{
  int i;
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; return 1; }
    return 0;
  case FW_LEFT: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; return 1; }
    return 0;
  case FW_UP:
    for (i = 0; i < nseq; i++) if (seq[i] > n) { n = seq[i]; return 1; }
    return 0;
  case FW_DOWN:
    for (i = nseq - 1; i >= 0; i--) if (seq[i] < n) { n = seq[i]; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  long v;
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact09x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  for (v = 1; v <= MAXN && nseq < MAXS; v++)
    if (like26(v)) seq[nseq++] = v;
  if (fw_open("twentysix fact 9: 26^2 = 676", 1000, 640)) {
    fputs("fact09x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
