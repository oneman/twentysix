/* fact11x.c - fact 11 of doc/facts.txt, in an X window.
 *
 *   26! = 403,291,461,126,605,635,584,000,000 has 27 digits: the number
 *   of orderings of the 26 letters. And 2^26 = 67,108,864 bytes is 64 MiB.
 *
 *   ./fact11x       one ordering of the 26 letters across the top (at
 *                   first the letters of "the quick brown fox jumps over
 *                   the lazy dog" in the order they first appear), and
 *                   under it the choices that made it: a staircase of 26,
 *                   25, ..., 1 letters still free, the one taken lit. The
 *                   number of the ordering among all 26! in alphabetical
 *                   order is worked out from the choices (each choice is
 *                   a digit of the factorial number system).
 *   ./fact11x N     the orderings of the first N letters (1 to 26)
 *
 * Left and right (or - and +) step N; down and up go to the next or
 * previous ordering; space picks one at random; escape or q quits.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)
#define LIMBS 4                    /* 26! < 10^27, base 10^9 */
#define BASE 1000000000u

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36, USED = 0x1c1f24 };

static const char *pangram = "THEQUICKBROWNFXJMPSVLAZYDG";
static int n = 26;
static char perm[27];             /* the ordering, as letters */

struct big { int n; uint32_t d[LIMBS]; };

static void mul_add(struct big *a, uint32_t m, uint32_t add)
{
  uint64_t carry = add;
  int i;
  for (i = 0; i < a->n; i++) {
    uint64_t t = (uint64_t)a->d[i] * m + carry;
    a->d[i] = t % BASE;
    carry = t / BASE;
  }
  if (carry && a->n < LIMBS) a->d[a->n++] = carry;
}

/* the decimal digits of a with commas */
static char *commas(const struct big *a, char *out)
{
  char s[40];
  int i, k = sprintf(s, "%u", a->d[a->n - 1]), len, j = 0;
  for (i = a->n - 2; i >= 0; i--) k += sprintf(s + k, "%09u", a->d[i]);
  len = strlen(s);
  for (i = 0; i < len; i++) {
    if (i && (len - i) % 3 == 0) out[j++] = ',';
    out[j++] = s[i];
  }
  out[j] = 0;
  return out;
}

/* the choice at each place: how many free letters come before the one taken */
static void digits(int *d)
{
  int i, j;
  for (i = 0; i < n; i++)
    for (d[i] = 0, j = i + 1; j < n; j++) d[i] += perm[j] < perm[i];
}

/* the ordering's place among all n! in alphabetical order, from 0 */
static void rank(struct big *k)
{
  int d[26], i;
  digits(d);
  k->n = 1; k->d[0] = 0;
  for (i = 0; i < n; i++) mul_add(k, n - i, d[i]);
}

static void start(void)
{
  int i, j = 0;
  for (i = 0; pangram[i]; i++)
    if (pangram[i] - 'A' < n) perm[j++] = pangram[i];
  perm[n] = 0;
}

/* the next (dir 1) or previous (dir -1) ordering, wrapping round */
static void step(int dir)
{
  int i, j;
  char t;
  for (i = n - 2; i >= 0 && (dir > 0 ? perm[i] > perm[i + 1] : perm[i] < perm[i + 1]); i--) ;
  if (i >= 0) {
    for (j = n - 1; dir > 0 ? perm[j] < perm[i] : perm[j] > perm[i]; j--) ;
    t = perm[i]; perm[i] = perm[j]; perm[j] = t;
  }
  for (i++, j = n - 1; i < j; i++, j--) { t = perm[i]; perm[i] = perm[j]; perm[j] = t; }
}

static void shuffle(void)
{
  int i;
  for (i = n - 1; i > 0; i--) {
    int j = rand() % (i + 1);
    char t = perm[i]; perm[i] = perm[j]; perm[j] = t;
  }
}

static void centre(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  if (tw <= w + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
}

static void draw(int w, int h)
{
  struct big k, f;
  int d[26], i, j, cw, ch, x, y, y0, tile, bottom = 4 * LINE + 8, room;
  char buf[200], num[64];

  digits(d);
  rank(&k);
  f.n = 1; f.d[0] = 1;
  for (i = 2; i <= n; i++) mul_add(&f, i, 0);

  fw_fill(0, 0, w, h, BG);
  if (n == 26)
    snprintf(buf, sizeof buf, "fact 11: 26! = 403,291,461,126,605,635,584,000,000 "
             "orderings of the 26 letters, a 27-digit number");
  else
    snprintf(buf, sizeof buf, "%d! = %s orderings of the first %d letters", n, commas(&f, num), n);
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: fewer or more letters   down/up: the "
          "next or previous ordering   space: a random one   escape: quit", DIM);

  cw = (w - 2 * MARGIN) / n;
  if (cw > 64) cw = 64;
  if (cw < 4) cw = 4;
  x = MARGIN + (w - 2 * MARGIN - n * cw) / 2;

  /* the ordering */
  y = MARGIN + 3 * LINE;
  tile = cw - 4 < 40 ? cw - 4 : 40;
  for (i = 0; i < n; i++) {
    buf[0] = perm[i]; buf[1] = 0;
    fw_fill(x + i * cw + (cw - tile) / 2, y, tile, tile, BLUE);
    centre(x + i * cw, y + (tile - FW_CHAR_H) / 2, cw, buf, FG);
  }

  /* the staircase of choices */
  y0 = y + tile + 10;
  fw_text(x, y0, "the letters still free at each place, the one taken lit:", DIM);
  y0 += LINE;
  room = h - y0 - bottom - 2 * LINE;
  ch = room / n;
  if (ch > cw) ch = cw;
  if (ch > 48) ch = 48;
  if (ch < 2) ch = 2;
  for (i = 0; i < n; i++) {
    char free[27];
    int nf = 0, cx = x + i * cw, pad = cw > 8 ? 2 : 0;
    for (j = i; j < n; j++) free[nf++] = perm[j];
    for (j = 0; j < nf; j++) {          /* sort the free letters */
      int m;
      for (m = j + 1; m < nf; m++)
        if (free[m] < free[j]) { char t = free[m]; free[m] = free[j]; free[j] = t; }
    }
    for (j = 0; j < nf; j++) {
      int cy = y0 + j * ch, taken = j == d[i];
      fw_fill(cx + pad, cy + (ch > 6), cw - 2 * pad, ch - (ch > 6), taken ? BLUE : CELL);
      if (ch >= FW_CHAR_H) {
        buf[0] = free[j]; buf[1] = 0;
        centre(cx, cy + (ch - FW_CHAR_H) / 2 + 1, cw, buf, taken ? FG : DIM);
      }
    }
    if (i == 0 && n == 26 && cw > 8)      /* the 26 choices for the first letter */
      fw_frame(cx, y0 - 1, cw, nf * ch + 2, 1, HOT);
    /* the number of choices here, under the column */
    snprintf(buf, sizeof buf, "x%d", n - i);
    centre(cx, y0 + n * ch + 4, cw, buf, i == 0 && n == 26 ? HOT : GREENFG);
    snprintf(buf, sizeof buf, "%d", d[i]);
    centre(cx, y0 + n * ch + 4 + LINE, cw, buf, DIM);
  }
  if (cw < 3 * FW_CHAR_W + 2)
    fw_text(x, y0 + n * ch + 4, "(the column widths are too small to label)", DIM);

  /* the count */
  y = h - bottom;
  {
    char prod[40];
    if (n >= 4) snprintf(prod, sizeof prod, "%d x %d x ... x 1", n, n - 1);
    else snprintf(prod, sizeof prod, "%s", n == 1 ? "1" : n == 2 ? "2 x 1" : "3 x 2 x 1");
    snprintf(buf, sizeof buf, "one letter from each column:  %s = %d! = %s orderings%s",
             prod, n, commas(&f, num), n == 26 ? ", 27 digits" : "");
  }
  fw_text(MARGIN, y, buf, FG);
  if (n == 26) {
    x = MARGIN + fw_textw("one letter from each column:  ");
    fw_fill(x - 2, y - 1, 2 * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, "26", DARK);
  }
  y += LINE;
  snprintf(buf, sizeof buf, "the grey numbers under the columns (free letters passed over) are "
           "the digits of its number in the factorial base:");
  fw_text(MARGIN, y, buf, DIM);
  y += LINE;
  mul_add(&k, 1, 1);
  snprintf(buf, sizeof buf, "this is ordering number %s of %s in alphabetical order",
           commas(&k, num), commas(&f, buf + 150));
  fw_text(MARGIN, y, buf, BLUEFG);
  y += LINE;
  if (n == 26)
    fw_text(MARGIN, y, "and 2^26 = 2^6 x 2^20 = 67,108,864 bytes is 64 MiB", DIM);
}

static int key(int c)
{
  switch (c) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_EQUAL: case FW_KP_PLUS:
    if (n < 26) { n++; start(); return 1; }
    return 0;
  case FW_LEFT: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; start(); return 1; }
    return 0;
  case FW_UP: step(-1); return 1;
  case FW_DOWN: step(1); return 1;
  case FW_SPACE: shuffle(); return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > 26) {
      fputs("usage: fact11x [N]   (N from 1 to 26)\n", stderr);
      return 2;
    }
    n = a;
  }
  srand(26);
  start();
  if (fw_open("twentysix fact 11: the 26! orderings of the alphabet", FW_W, FW_H)) {
    fputs("fact11x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
