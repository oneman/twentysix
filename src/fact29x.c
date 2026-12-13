/* fact29x.c - fact 29 of doc/facts.txt, in an X window.
 *
 *   Spreadsheet column labels A, B, ..., Z, AA, AB, ... are bijective
 *   base-26 numerals.
 *
 *   ./fact29x       a spreadsheet: the column labels across the top and
 *                   each column's number in the first row, column Z (26)
 *                   lit; under it the lit label taken apart, letter by
 *                   letter: each place a row of the 26 digits A = 1 to
 *                   Z = 26 with its letter lit, times the place values 1,
 *                   26, 676, ...; and the counts of labels of each length
 *   ./fact29x N     start at column N (1 to 10^9), or at a label: AA
 *
 * Left and right (or - and +) step one column, up and down 26; escape
 * or q quits.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)
#define MAXCOL 1000000000ull

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36, HEAD = 0x1e2127, LIT = 0x3a3324 };

typedef unsigned long long u64;
static u64 col = 26;

static char *label(u64 n, char *s)
{
  char t[32];
  int k = 0, i;
  while (n) { n--; t[k++] = 'A' + n % 26; n /= 26; }
  for (i = 0; i < k; i++) s[i] = t[k - 1 - i];
  s[k] = 0;
  return s;
}

static void centre(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = (int)strlen(s) * FW_CHAR_W;
  if (tw <= w) fw_text(x + (w - tw) / 2, y, s, rgb);
}

static void draw(int w, int h)
{
  int rowh = 22, rowhead = 6 * FW_CHAR_W, cw = 9 * FW_CHAR_W, ncol, rows = 6, r, k, x, y, len, bw;
  u64 first, c, sum = 0;
  char buf[200], s[32];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 29: spreadsheet column labels A, B, ..., Z, AA, AB, ... are "
          "bijective base-26 numerals (digits A = 1 to Z = 26, no zero)", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: the column before or after   up/down: "
          "26 columns back or on   escape: quit", DIM);

  /* the sheet, its columns wide enough for the numbers */
  snprintf(buf, sizeof buf, "%llu", col + 20);
  if (((int)strlen(buf) + 3) * FW_CHAR_W > cw) cw = ((int)strlen(buf) + 3) * FW_CHAR_W;
  ncol = (w - 2 * MARGIN - rowhead) / cw;
  if (ncol < 3) ncol = 3;
  first = col > (u64)ncol / 2 ? col - ncol / 2 : 1;
  y = MARGIN + 3 * LINE;
  fw_fill(MARGIN, y, rowhead - 1, rowh - 1, HEAD);
  for (k = 0; k < ncol; k++) {
    c = first + k;
    x = MARGIN + rowhead + k * cw;
    fw_fill(x, y, cw - 1, rowh - 1, c == col ? HOT : HEAD);
    centre(x, y + (rowh - FW_CHAR_H) / 2, cw, label(c, s), c == col ? DARK : c == 26 ? HOT : FG);
  }
  for (r = 1; r <= rows; r++) {
    int ry = y + r * rowh;
    snprintf(buf, sizeof buf, "%d", r);
    fw_fill(MARGIN, ry, rowhead - 1, rowh - 1, HEAD);
    centre(MARGIN, ry + (rowh - FW_CHAR_H) / 2, rowhead, buf, DIM);
    for (k = 0; k < ncol; k++) {
      c = first + k;
      x = MARGIN + rowhead + k * cw;
      fw_fill(x, ry, cw - 1, rowh - 1, c == col ? LIT : CELL);
      if (r == 1) {
        snprintf(buf, sizeof buf, "%llu", c);
        fw_text(x + cw - 4 - (int)strlen(buf) * FW_CHAR_W, ry + (rowh - FW_CHAR_H) / 2, buf,
                c == col ? HOT : FG);
      }
    }
  }
  fw_text(MARGIN, y + (rows + 1) * rowh + 6, "row 1 holds each column's number, "
          "=COLUMN() in a spreadsheet", DIM);

  /* the lit label, letter by letter */
  label(col, s);
  len = strlen(s);
  y += (rows + 1) * rowh + 6 + 2 * LINE;
  snprintf(buf, sizeof buf, "column %s, letter by letter: each place holds one of 26 digits, "
           "A = 1 to Z = 26, and there is no 0", s);
  fw_text(MARGIN, y, buf, FG);
  y += LINE + 4;
  x = MARGIN + 13 * FW_CHAR_W;
  bw = (w - x - MARGIN - 36 * FW_CHAR_W) / 26;
  if (bw > 30) bw = 30;
  rowh = (h - y - MARGIN - 5 * LINE) / (len > 3 ? len : 3);
  if (rowh > 30) rowh = 30;
  if (rowh < FW_CHAR_H + 2) rowh = FW_CHAR_H + 2;
  /* at least three places: the ones a short label leaves out hold no
   * letter at all, rather than a 0 */
  for (k = len < 3 ? len - 3 : 0, r = 0; k < len; k++, r++) {
    u64 d = k >= 0 ? (u64)(s[k] - 'A' + 1) : 0, pv = 1;
    int ry = y + r * rowh, j;
    for (j = k + 1; j < len; j++) pv *= 26;
    snprintf(buf, sizeof buf, "x %llu", pv);
    fw_text(MARGIN, ry + (rowh - FW_CHAR_H) / 2, buf, k >= 0 ? GREENFG : DIM);
    for (j = 0; j < 26; j++) {
      int lit = j + 1 == (int)d;
      fw_fill(x + j * bw, ry, bw - 1, rowh - 2, lit ? (col == 26 ? HOT : BLUE) : k >= 0 ? CELL : HEAD);
      buf[0] = 'A' + j; buf[1] = 0;
      centre(x + j * bw, ry + (rowh - 2 - FW_CHAR_H) / 2, bw, buf,
             lit ? (col == 26 ? DARK : FG) : k >= 0 ? DIM : CELL);
    }
    if (k >= 0)
      snprintf(buf, sizeof buf, "%s%c = %llu x %llu = %llu", sum ? "+ " : "  ", s[k], d, pv, d * pv);
    else
      snprintf(buf, sizeof buf, "  no letter here");
    fw_text(x + 26 * bw + 10, ry + (rowh - FW_CHAR_H) / 2, buf, k >= 0 ? FG : DIM);
    sum += d * pv;
  }
  y += r * rowh + 6;
  snprintf(buf, sizeof buf, "%s = %llu", s, sum);
  fw_text(x + 26 * bw + 10 + 2 * FW_CHAR_W, y, buf, HOT);

  /* how many labels of each length */
  y = h - MARGIN - 3 * LINE;
  x = MARGIN;
  {
    u64 n = 26, from = 1;
    int shown = 0;
    for (k = 1; k <= 4 || k <= len; k++, from += n, n *= 26) {
      int cur = len == k;
      if (k == 4 && len > 4) continue;   /* show 1, 2, 3 and the lit one */
      if (k > 4 && k < len) continue;
      shown++;
      snprintf(buf, sizeof buf, "%d letter%s: 26^%d = %llu labels, %llu to %llu", k,
               k > 1 ? "s" : "", k, n, from, from + n - 1);
      if (cur) fw_fill(x - 2, y - 1, (int)strlen(buf) * FW_CHAR_W + 4, FW_CHAR_H + 2, LIT);
      fw_text(x, y, buf, cur ? FG : DIM);
      if (shown % 2) x = MARGIN + (w - 2 * MARGIN) / 2;
      else { x = MARGIN; y += LINE; }
    }
  }
  fw_text(MARGIN, y + 4, "one letter carries log2 26 = 4.70 bits", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_EQUAL: case FW_KP_PLUS:
    if (col < MAXCOL) { col++; return 1; }
    return 0;
  case FW_LEFT: case FW_MINUS: case FW_KP_MINUS:
    if (col > 1) { col--; return 1; }
    return 0;
  case FW_DOWN:
    if (col + 26 <= MAXCOL) { col += 26; return 1; }
    return 0;
  case FW_UP:
    if (col > 26) { col -= 26; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    const char *a = argv[1];
    int i, digits = 1, letters = 1;
    u64 n = 0;
    for (i = 0; a[i]; i++) {
      digits = digits && isdigit((unsigned char)a[i]);
      letters = letters && (a[i] | 32) >= 'a' && (a[i] | 32) <= 'z';
    }
    if (*a && digits && i <= 10) n = strtoull(a, 0, 10);
    if (*a && letters && i <= 6)
      for (i = 0; a[i]; i++) n = n * 26 + (u64)((a[i] | 32) - 'a' + 1);
    if (n < 1 || n > MAXCOL) {
      fputs("usage: fact29x [N | LABEL]   (column 1 to 10^9)\n", stderr);
      return 2;
    }
    col = n;
  }
  if (fw_open("twentysix fact 29: column labels in bijective base 26", 1000, 640)) {
    fputs("fact29x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
