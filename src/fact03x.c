/* fact03x.c - fact 3 of doc/facts.txt, in an X window.
 *
 *   26 is the 10th semiprime.
 *
 *   ./fact03x       the numbers from 1 in rows of 26: primes green,
 *                   semiprimes blue and numbered, the 10th, 26, lit up;
 *                   under that the table of primes p x q with p <= q,
 *                   where the same ten products fill the corner up to 26
 *   ./fact03x N     the Nth semiprime instead (1 to 40)
 *
 * Left and right (or - and +) step to the semiprime before or after;
 * escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define ROW 26
#define MAXN 40
#define MAXV 200

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, ONE = 0x1c1f24,
       COMP = 0x2a2e36, PRIME = 0x2f6b3f, EDGE = 0x6fdc6f, SEMI = 0x2f4f7f,
       SEMIFG = 0x7fb4ff, LATER = 0x232a36, HOT = 0xffb347, DARK = 0x14161a };

static unsigned spf[MAXV + 1];     /* smallest prime factor */
static unsigned ord[MAXV + 1];     /* k if v is the kth semiprime, else 0 */
static unsigned semi[MAXN + 1];    /* semi[k] = the kth semiprime */
static int n = 10;

static int isprime(unsigned v) { return v > 1 && spf[v] == v; }
static int len(unsigned v) { int d = 1; while (v >= 10) { v /= 10; d++; } return d; }

static void label(int x, int y, int cell, const char *s, unsigned rgb)
{
  int w = (int)strlen(s) * FW_CHAR_W;
  if (cell >= w + 4 && cell >= FW_CHAR_H + 2)
    fw_text(x + (cell - w) / 2, y, s, rgb);
}

static void draw(int w, int h)
{
  unsigned top = semi[n], last, v, p, q, cols[64], nc = 0, k;
  int rows, cell, x, y, y0, tcell, nr = 0;
  char buf[200];

  last = top <= ROW ? ROW : (top + ROW - 1) / ROW * ROW;
  rows = last / ROW;
  for (q = 2; 2 * q <= top && nc < 64; q++)
    if (isprime(q)) cols[nc++] = q;
  for (p = 2; p * p <= top; p++)
    if (isprime(p)) nr++;

  fw_fill(0, 0, w, h, BG);
  if (n == 10) snprintf(buf, sizeof buf, "fact 3: 26 is the 10th semiprime");
  else snprintf(buf, sizeof buf, "the semiprime number %d is %u", n, top);
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4,
          "a semiprime is a product of two primes   left/right: the one before or "
          "after   escape: quit", DIM);

  /* the numbers in rows of 26 */
  y0 = MARGIN + 3 * (FW_CHAR_H + 4);
  cell = (w - 2 * MARGIN) / ROW;
  if (cell * rows > (h - y0) * 4 / 10) cell = (h - y0) * 4 / 10 / rows;
  if (cell < 2) cell = 2;
  for (v = 1; v <= last; v++) {
    int pad = cell > 6, two = cell >= 2 * FW_CHAR_H + 6;
    unsigned bg = v == 1 ? ONE : isprime(v) ? PRIME : COMP, fg = FG;
    x = MARGIN + (int)((v - 1) % ROW) * cell;
    y = y0 + (int)((v - 1) / ROW) * cell;
    if (ord[v]) bg = v == top ? HOT : v < top ? SEMI : LATER;
    if (v == top) fg = DARK;
    fw_fill(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, bg);
    if (v == 26 && v != top && cell >= 8)    /* 26 stays marked */
      fw_frame(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, 2, HOT);
    snprintf(buf, sizeof buf, "%u", v);
    label(x, y + (two && ord[v] ? cell / 2 - FW_CHAR_H : (cell - FW_CHAR_H) / 2), cell, buf,
          ord[v] > (unsigned)n ? DIM : fg);
    if (two && ord[v]) {
      snprintf(buf, sizeof buf, "#%u", ord[v]);
      label(x, y + cell / 2 + 1, cell, buf, v == top ? DARK : ord[v] < (unsigned)n ? SEMIFG : DIM);
    }
  }

  /* the table of p x q with p <= q */
  y = y0 + rows * cell + 20;
  fw_text(MARGIN, y, "the same as products of two primes, p x q with p <= q:", DIM);
  y += FW_CHAR_H + 8;
  tcell = (w - 2 * MARGIN) / (int)(nc + 1);
  if (tcell > 48) tcell = 48;
  if (tcell * (nr + 1) > h - y - 3 * (FW_CHAR_H + 6)) tcell = (h - y - 3 * (FW_CHAR_H + 6)) / (nr + 1);
  if (tcell < 2) tcell = 2;
  for (k = 0; k < nc; k++) {
    snprintf(buf, sizeof buf, "%u", cols[k]);
    label(MARGIN + (int)(k + 1) * tcell, y + (tcell - FW_CHAR_H) / 2, tcell, buf, EDGE);
  }
  label(MARGIN, y + (tcell - FW_CHAR_H) / 2, tcell, "x", DIM);
  for (p = 2, k = 0; p * p <= top; p++) {
    unsigned c;
    int ry;
    if (!isprime(p)) continue;
    ry = y + (int)(++k) * tcell;
    snprintf(buf, sizeof buf, "%u", p);
    label(MARGIN, ry + (tcell - FW_CHAR_H) / 2, tcell, buf, EDGE);
    for (c = 0; c < nc; c++) {
      int cx = MARGIN + (int)(c + 1) * tcell, pad = tcell > 6;
      v = p * cols[c];
      if (cols[c] < p || v > top) continue;
      fw_fill(cx + pad, ry + pad, tcell - 2 * pad, tcell - 2 * pad, v == top ? HOT : SEMI);
      if (v == 26 && v != top && tcell >= 8)
        fw_frame(cx + pad, ry + pad, tcell - 2 * pad, tcell - 2 * pad, 2, HOT);
      snprintf(buf, sizeof buf, "%u", v);
      label(cx, ry + (tcell - FW_CHAR_H) / 2, tcell, buf, v == top ? DARK : FG);
    }
  }

  /* the list, and the sentence */
  y = h - MARGIN - 2 * (FW_CHAR_H + 6);
  x = MARGIN;
  for (k = 1; k <= (unsigned)n && x < w - MARGIN - 6 * FW_CHAR_W; k++) {
    snprintf(buf, sizeof buf, "%u", semi[k]);
    if (k == (unsigned)n) fw_fill(x - 2, y - 1, len(semi[k]) * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, k == (unsigned)n ? DARK : SEMIFG);
    x += (len(semi[k]) + 1) * FW_CHAR_W;
  }
  y += FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "%u = %u x %u, and it is semiprime number %d", top, spf[top],
           top / spf[top], n);
  fw_text(MARGIN, y, buf, HOT);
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
  unsigned v, d, k = 0;

  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact03x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  for (v = 2; v <= MAXV; v++) {
    for (d = 2; d * d <= v && v % d; d++) ;
    spf[v] = d * d <= v ? d : v;
  }
  for (v = 4; v <= MAXV && k < MAXN; v++)
    if (spf[v] < v && isprime(v / spf[v])) { ord[v] = ++k; semi[k] = v; }
  if (fw_open("twentysix fact 3: the 10th semiprime", 1000, 640)) {
    fputs("fact03x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
