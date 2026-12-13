/* fact02x.c - fact 2 of doc/facts.txt, in an X window.
 *
 *   26 is the sum of the first four odd primes: 3 + 5 + 7 + 11 = 26.
 *
 *   ./fact02x       a staircase: one row of squares for each of 3, 5, 7
 *                   and 11, each row starting where the one above ends,
 *                   and under them all 26 in one row, lettered a to z;
 *                   then the alphabet in the 5x5 letters, cut into runs
 *                   of 3, 5, 7 and 11
 *   ./fact02x N     the sum of the first N odd primes instead (1 to 8)
 *
 * Left and right (or - and +) take one odd prime away or add the next;
 * escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "letters.h"

#define MARGIN 16
#define MAXN 8

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, COMP = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a };

static const unsigned RUN[] = { 0x7fb4ff, 0x8fd18f, 0xe5a0ff, 0xffb347,
                                0xff6b6b, 0x6fdcdc, 0xf0e070, 0xc0a0ff };
#define NRUN (sizeof RUN / sizeof RUN[0])

static unsigned odd[MAXN];
static int n = 4;

static int width(unsigned v) { int d = 1; while (v >= 10) { v /= 10; d++; } return d * FW_CHAR_W; }

static unsigned dim(unsigned rgb)   /* the color at about a third */
{
  return ((rgb >> 16 & 0xff) * 3 / 8) << 16 | ((rgb >> 8 & 0xff) * 3 / 8) << 8 |
         (rgb & 0xff) * 3 / 8;
}

static void glyph(int x, int y, int letter, int s, unsigned rgb)
{
  int r, c;
  for (r = 0; r < GRID; r++)
    for (c = 0; c < GRID; c++)
      if (LETTERS[letter][r][c] == '#') fw_fill(x + c * s, y + r * s, s - 1, s - 1, rgb);
}

/* square number i (from 0) of the sum, lettered when there are 26 */
static void square(int x, int y, int cell, unsigned i, unsigned sum, unsigned rgb, int lit)
{
  char buf[16];
  int pad = cell > 6;

  fw_fill(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, lit ? rgb : dim(rgb));
  if (sum == 26) snprintf(buf, sizeof buf, "%c", 'a' + i);
  else snprintf(buf, sizeof buf, "%u", i + 1);
  if (cell >= (int)strlen(buf) * FW_CHAR_W + 4 && cell >= FW_CHAR_H + 2)
    fw_text(x + (cell - (int)strlen(buf) * FW_CHAR_W) / 2, y + (cell - FW_CHAR_H) / 2 + 1,
            buf, lit ? DARK : FG);
}

static void draw(int w, int h)
{
  unsigned sum = 0, at, i;
  int k, cell, x, y, top, room;
  char buf[256];
  size_t len = 0;

  for (k = 0; k < n; k++) sum += odd[k];

  fw_fill(0, 0, w, h, BG);
  if (n == 4)
    snprintf(buf, sizeof buf, "fact 2: 26 is the sum of the first four odd primes");
  else
    snprintf(buf, sizeof buf, "the sum of the first %d odd primes is %u", n, sum);
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4,
          "left/right: one odd prime fewer or more   escape: quit", DIM);

  /* the sum written out, each prime in the color of its run */
  y = MARGIN + 3 * (FW_CHAR_H + 4);
  x = MARGIN;
  for (k = 0; k < n; k++) {
    snprintf(buf, sizeof buf, "%u", odd[k]);
    fw_text(x, y, buf, RUN[k % NRUN]);
    x += width(odd[k]);
    if (k + 1 < n) { fw_text(x, y, " + ", DIM); x += 3 * FW_CHAR_W; }
  }
  snprintf(buf, sizeof buf, " = %u", sum);
  fw_text(x, y, buf, FG);

  /* the staircase, then all of them in one row */
  top = y + FW_CHAR_H + 16;
  room = (h - top) * (n == 4 ? 5 : 7) / 10;
  cell = (w - 2 * MARGIN) / (int)sum;
  if (cell > 44) cell = 44;
  if (cell * (n + 1) + 8 > room) cell = (room - 8) / (n + 1);
  if (cell < 2) cell = 2;
  for (k = 0, at = 0; k < n; at += odd[k], k++) {
    y = top + k * cell;
    for (i = 0; i < odd[k]; i++)
      square(MARGIN + (int)(at + i) * cell, y, cell, at + i, sum, RUN[k % NRUN], 0);
    snprintf(buf, sizeof buf, "%u", odd[k]);
    if (cell >= FW_CHAR_H)
      fw_text(MARGIN + (int)(at + odd[k]) * cell + 6, y + (cell - FW_CHAR_H) / 2 + 1, buf,
              RUN[k % NRUN]);
  }
  y = top + n * cell + 8;
  for (k = 0, at = 0; k < n; at += odd[k], k++)
    for (i = 0; i < odd[k]; i++)
      square(MARGIN + (int)(at + i) * cell, y, cell, at + i, sum, RUN[k % NRUN], 1);
  snprintf(buf, sizeof buf, "%u", sum);
  if (cell >= FW_CHAR_H)
    fw_text(MARGIN + (int)sum * cell + 6, y + (cell - FW_CHAR_H) / 2 + 1, buf, FG);
  if (sum > 26) {  /* where 26 falls in the row */
    x = MARGIN + 26 * cell;
    fw_fill(x - 1, y - 4, 2, cell + 8, HOT);
    fw_text(x - 2 * FW_CHAR_W - 3, y + cell + 6, "26", HOT);
  }
  y += cell + 24 + (sum > 26 ? FW_CHAR_H : 0);

  if (sum == 26) {
    /* the alphabet in the 5x5 letters, cut into runs of 3 5 7 11 */
    int s = (w - 2 * MARGIN) / (26 * 6 + (n - 1) * 4);
    int gy = y;
    if (s > (h - y - 3 * (FW_CHAR_H + 6)) / 5) s = (h - y - 3 * (FW_CHAR_H + 6)) / 5;
    if (s < 1) s = 1;
    x = MARGIN;
    for (k = 0, at = 0; k < n; at += odd[k], k++) {
      int x0 = x;
      for (i = 0; i < odd[k]; i++, x += 6 * s)
        glyph(x, y, at + i, s, RUN[k % NRUN]);
      gy = y + 5 * s + 6;
      fw_fill(x0, gy, x - x0 - s, 2, RUN[k % NRUN]);
      snprintf(buf, sizeof buf, "%u", odd[k]);
      fw_text(x0 + (x - x0 - s - width(odd[k])) / 2, gy + 6, buf, RUN[k % NRUN]);
      x += 4 * s;
    }
    y = gy + FW_CHAR_H + 16;
    fw_text(MARGIN, y, "the 26 letters, cut into runs of the first four odd primes", FG);
    y += FW_CHAR_H + 10;
  }

  /* the running sums, this one lit and 26 always marked */
  fw_text(MARGIN, y, "running sums of the odd primes:", DIM);
  x = MARGIN + 32 * FW_CHAR_W;
  for (k = 0, sum = 0; k < MAXN; k++) {
    sum += odd[k];
    len = snprintf(buf, sizeof buf, "%u", sum);
    if (k + 1 == n) fw_fill(x - 2, y - 1, (int)len * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, k + 1 == n ? DARK : sum == 26 ? HOT : FG);
    x += ((int)len + 1) * FW_CHAR_W;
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
  unsigned c, d;
  int k = 0;

  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > MAXN) {
      fprintf(stderr, "usage: fact02x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = v;
  }
  for (c = 3; k < MAXN; c += 2) {
    for (d = 3; d * d <= c && c % d; d += 2) ;
    if (d * d > c) odd[k++] = c;
  }
  if (fw_open("twentysix fact 2: the sum of the first four odd primes", 1000, 640)) {
    fputs("fact02x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
