/* fact10x.c - fact 10 of doc/facts.txt, in an X window.
 *
 *   26 in other bases: 11010 in binary, 222 in base 3 (= 3^3 - 1, the
 *   largest three digit number), 101 in base 5 (a palindrome), 22 in
 *   base 12, 11 in base 25, 1A in hexadecimal.
 *
 *   ./fact10x       26 cells sorted into place-value blocks for one base:
 *                   in base 3, two 3 x 3 squares, two rods of 3 and two
 *                   units (222); one cell more would fill 3^3 = 27.
 *                   Under that 26 in every base from 2 to 36, palindromes
 *                   and repdigits marked
 *   ./fact10x N [B] the same for N (1 to 999), starting in base B
 *
 * Left and right step the base from 2 to 36, up and down (or - and +)
 * step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 999

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       HOT = 0xffb347, DARK = 0x14161a };

static const char DIG[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static int n = 26, base = 3;

static int digits(int v, int b, int *d)    /* d[0] is the units */
{
  int k = 0;
  do { d[k++] = v % b; v /= b; } while (v);
  return k;
}

static int ipow(int b, int e) { int r = 1; while (e-- > 0) r *= b; return r; }

/* the shape of one block of place i: bw x bh cells */
static void shape(int i, int *bw, int *bh) { *bw = ipow(base, i / 2); *bh = ipow(base, (i + 1) / 2); }

static void ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  if (w >= tw + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
  else if (w >= FW_CHAR_W) fw_text(x, y, s, rgb);
}

/* width of all the blocks at cell size u */
static int span(const int *d, int k, int u, int gap)
{
  int i, x = 0, bw, bh;
  for (i = k - 1; i >= 0; i--) {
    int gw;
    shape(i, &bw, &bh);
    gw = i ? d[i] * bw * u + (d[i] - 1) * 4 : u;
    if (gw < 7 * FW_CHAR_W) gw = 7 * FW_CHAR_W;
    x += gw + gap;
  }
  return x;
}

static void block(int x, int y, int bw, int bh, int u, unsigned fill)
{
  int i;
  fw_fill(x, y, bw * u, bh * u, fill);
  if (u >= 4) {
    for (i = 1; i < bw; i++) fw_fill(x + i * u, y, 1, bh * u, BG);
    for (i = 1; i < bh; i++) fw_fill(x, y + i * u, bw * u, 1, BG);
  }
  fw_frame(x, y, bw * u, bh * u, 1, FG);
}

static void draw(int w, int h)
{
  int d[16], k = digits(n, base, d), i, j, u, x, y, top, tall = 1, bw, bh, gap = 28, rep, pal;
  int full;
  enum { TW = 4 * FW_CHAR_W };      /* a digit's tile */
  char buf[200], s[32];

  for (i = 0; i < k; i++) s[i] = DIG[d[k - 1 - i]];
  s[k] = 0;
  for (rep = 1, i = 1; i < k; i++) rep = rep && d[i] == d[0];
  for (pal = 1, i = 0; i < k / 2; i++) pal = pal && d[i] == d[k - 1 - i];
  full = rep && d[0] == base - 1 && k > 1;

  fw_fill(0, 0, w, h, BG);
  if (n == 26)
    top = MARGIN + fw_wrap(MARGIN, MARGIN, w - 2 * MARGIN, "fact 10: 26 in other bases: 11010 in binary, 222 in base 3 "
            "(= 3^3 - 1), 101 in base 5, 22 in base 12, 11 in base 25, 1A in hexadecimal", FG);
  else {
    snprintf(buf, sizeof buf, "%d in other bases", n);
    top = MARGIN + fw_wrap(MARGIN, MARGIN, w - 2 * MARGIN, buf, FG);
  }
  fw_text(MARGIN, top, "left/right: the base before or after   "
          "up/down: the number before or after   escape or q: quit", DIM);

  /* the numeral, digit by digit with its place value */
  top += 2 * FW_LINE;
  snprintf(buf, sizeof buf, "%d in base %d is", n, base);
  fw_text(MARGIN, top + 8, buf, FG);
  x = MARGIN + (fw_textw(buf) + 2 * FW_CHAR_W);
  for (i = 0; i < k; i++) {
    int e = k - 1 - i;
    char pv[24];
    fw_fill(x, top, TW, FW_CHAR_H + 12, n == 26 ? HOT : BLUE);
    snprintf(pv, sizeof pv, "%c", s[i]);
    ctext(x, top + 6, TW, pv, n == 26 ? DARK : FG);
    if (e == 0) snprintf(pv, sizeof pv, "1s");
    else if (e == 1) snprintf(pv, sizeof pv, "%ds", base);
    else snprintf(pv, sizeof pv, "%d^%d", base, e);
    ctext(x, top + FW_CHAR_H + 16, TW, pv, DIM);
    x += TW + 8;
  }
  snprintf(buf, sizeof buf, "%s%s%s", pal && k > 1 ? "a palindrome" : "",
           rep && k > 1 ? (pal ? ", a repdigit" : "a repdigit") : "",
           full ? ", all digits b - 1: the largest with that many" : k == 1 ? "one digit" : "");
  fw_text(x + 10, top + 6, buf, GREENFG);

  /* the blocks */
  top += 2 * FW_CHAR_H + 40;
  for (i = 1; i < k; i++) { shape(i, &bw, &bh); if (bh > tall) tall = bh; }
  if (d[0] > tall) tall = d[0];
  if (full && tall < d[0] + 1) tall = d[0] + 1;
  {
    int strip = h - MARGIN - 7 * (FW_CHAR_H + 5) - FW_CHAR_H - 8;
    int room = strip - (top + FW_CHAR_H + 4) - 8 - FW_CHAR_H - 16;
    u = room / tall;
    if (u > 64) u = 64;
    while (u > 1 && span(d, k, u, gap) > w - 2 * MARGIN - (full ? 120 : 0)) u--;
    if (u < 1) u = 1;
  }
  y = top + FW_CHAR_H + 4;
  for (i = k - 1, x = MARGIN; i >= 0; i--) {
    unsigned fill = i % 2 ? GREEN : BLUE;
    int gw;
    shape(i, &bw, &bh);
    if (i == 0) { bw = 1; bh = d[0]; }
    gw = i ? d[i] * bw * u + (d[i] - 1) * 4 : u;
    if (i == 0 && d[0]) block(x, y + tall * u - bh * u, 1, bh, u, fill);
    for (j = 0; i && j < d[i]; j++) block(x + j * (bw * u + 4), y + tall * u - bh * u, bw, bh, u, fill);
    if (i == 0) snprintf(buf, sizeof buf, "%d x 1", d[0]);
    else snprintf(buf, sizeof buf, "%d x %d", d[i], ipow(base, i));
    ctext(x, top, gw < 7 * FW_CHAR_W ? 7 * FW_CHAR_W : gw, buf, i % 2 ? GREENFG : BLUEFG);
    if (i == 0 && full) {       /* the one cell more that would make base^k */
      fw_frame(x, y + tall * u - (d[0] + 1) * u, u, u, 1, HOT);
      snprintf(buf, sizeof buf, "+1 = %d = %d^%d", n + 1, base, k);
      fw_text(x + u + 8, y + tall * u - (d[0] + 1) * u + (u - FW_CHAR_H) / 2, buf, HOT);
    }
    x += (gw < 7 * FW_CHAR_W ? 7 * FW_CHAR_W : gw) + gap;
  }
  y += tall * u + 8;
  {
    int len = 0;
    for (i = k - 1; i >= 0; i--)
      len += snprintf(buf + len, sizeof buf - len, i == k - 1 ? "%d x %d" : " + %d x %d",
                      d[i], ipow(base, i));
    snprintf(buf + len, sizeof buf - len, " = %d", n);
    fw_text(MARGIN, y, buf, n == 26 ? HOT : FG);
  }

  /* every base */
  y = h - MARGIN - 7 * (FW_CHAR_H + 5);
  fw_text(MARGIN, y - FW_CHAR_H - 8, "in every base (green: palindrome, blue: repdigit):", DIM);
  for (j = 2; j <= 36; j++) {
    int dd[16], kk = digits(n, j, dd), r = 1, p = 1, col = (j - 2) / 7, row = (j - 2) % 7;
    int cw = (w - 2 * MARGIN) / 5, cx = MARGIN + col * cw, cy = y + row * (FW_CHAR_H + 5), len;
    char t[32];
    for (i = 1; i < kk; i++) r = r && dd[i] == dd[0];
    for (i = 0; i < kk / 2; i++) p = p && dd[i] == dd[kk - 1 - i];
    for (i = 0; i < kk; i++) t[i] = DIG[dd[kk - 1 - i]];
    t[kk] = 0;
    len = snprintf(buf, sizeof buf, "base %2d: %s", j, t);
    if (kk == 1) snprintf(buf + len, sizeof buf - len, " (one digit)");
    if (j == base) fw_fill(cx - 3, cy - 2, cw - 8, FW_CHAR_H + 3, n == 26 ? HOT : CELL);
    fw_text(cx, cy, buf, j == base && n == 26 ? DARK : kk == 1 ? DIM : r ? BLUEFG : p ? GREENFG : FG);
  }
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: if (base < 36) { base++; return 1; } return 0;
  case FW_LEFT: if (base > 2) { base--; return 1; } return 0;
  case FW_UP: case FW_EQUAL: case FW_KP_PLUS: if (n < MAXN) { n++; return 1; } return 0;
  case FW_DOWN: case FW_MINUS: case FW_KP_MINUS: if (n > 1) { n--; return 1; } return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int i;
  for (i = 1; i < argc && i < 3; i++) {
    char *end;
    long a = strtol(argv[i], &end, 10);
    if (*end || end == argv[i] || a < (i == 1 ? 1 : 2) || a > (i == 1 ? MAXN : 36) || argc > 3) {
      fprintf(stderr, "usage: fact10x [N [B]]   (N from 1 to %d, B from 2 to 36)\n", MAXN);
      return 2;
    }
    if (i == 1) n = a; else base = a;
  }
  if (fw_open("twentysix fact 10: 26 in other bases", FW_W, FW_H)) {
    fputs("fact10x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
