/* fact01x.c - fact 1 of doc/facts.txt, in an X window.
 *
 *   26 is in the middle of the first prime gap of size 5 between
 *   primes 9 and 10.
 *
 *   ./fact01x       the numbers from 1 in rows of 30, primes in green
 *                   with their prime number under them, the gap between
 *                   primes 9 and 10 in orange and its middle, 26, lit up;
 *                   under that the gap after each prime as a bar, so the
 *                   one of size 5 stands taller than every gap before it
 *   ./fact01x N     start at the first prime gap of size N instead
 *
 * Left and right (or - and +) step to the first gap of the next smaller
 * or larger size; escape or q quits. Rows of 30 put every prime after 5
 * in one of 8 columns (30k + 1 7 11 13 17 19 23 29).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "primegap.h"

#define MARGIN 16
#define COLS 30
#define MAXQ 3000     /* sizes whose first gap ends past this are skipped */
#define MAXSIZE 33

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, ONE = 0x1c1f24,
       COMP = 0x2a2e36, PRIME = 0x2f6b3f, EDGE = 0x6fdc6f, GAP = 0x7a4f1a,
       HOT = 0xffb347, DARK = 0x14161a };

static unsigned char *comp;      /* sieved up to MAXQ */
static uint32_t *index_of;       /* prime number of each prime */
static struct primegap gap[MAXSIZE + 1];
static int have[MAXSIZE + 1];
static int size = 5;

static int ndigits(uint32_t n) { int d = 1; while (n >= 10) { n /= 10; d++; } return d; }

/* the gap after each prime up to prime g->index, as a bar of squares */
static void bars(const struct primegap *g, int x0, int y0, int w, int h)
{
  uint32_t i, n, p = 2, q, nb = g->index, mid = g->p + 1 + g->size / 2;
  int bw = w / (int)nb, u, top = 0, label;
  char buf[32];

  if (bw > 96) bw = 96;
  if (bw < 1) bw = 1;
  for (n = 3, i = 1, q = 2; i <= nb; n++)  /* the biggest gap so far is this one */
    if (!comp[n]) { if (n - q - 1 > (uint32_t)top) top = n - q - 1; q = n; i++; }
  label = bw >= 4 * FW_CHAR_W ? 1 : 0;
  u = (h - FW_CHAR_H - 4 - (label ? FW_CHAR_H + 4 : 0)) / (top ? top : 1);
  if (u > bw) u = bw;
  if (u < 1) u = 1;

  fw_text(x0, y0, "composites between prime k and prime k + 1, for each k", DIM);
  y0 += FW_CHAR_H + 4 + top * u;              /* the baseline */
  fw_fill(x0, y0, (int)nb * bw, 1, DIM);
  for (i = 1; i <= nb; i++) {
    int x = x0 + (int)(i - 1) * bw, pad = bw > 6 ? 1 : 0, k;
    for (q = p + 1; comp[q]; q++) ;
    for (k = 0, n = p + 1; n < q; n++, k++) {
      unsigned c = i == g->index ? (n == mid ? HOT : GAP) : COMP;
      fw_fill(x + pad, y0 - (k + 1) * u + (u > 3), bw - 2 * pad, u - (u > 3), c);
      if (u >= FW_CHAR_H + 4 && bw >= ndigits(n) * FW_CHAR_W + 4) {
        snprintf(buf, sizeof buf, "%u", n);
        fw_text(x + (bw - ndigits(n) * FW_CHAR_W) / 2, y0 - (k + 1) * u + (u - FW_CHAR_H) / 2 + 1,
                buf, n == mid ? DARK : i == g->index ? FG : DIM);
      }
    }
    if (label) {
      snprintf(buf, sizeof buf, "#%u", i);
      fw_text(x + (bw - (int)strlen(buf) * FW_CHAR_W) / 2, y0 + 4, buf,
              i == g->index ? EDGE : DIM);
    }
    p = q;
  }
}

static void draw(int w, int h)
{
  const struct primegap *g = &gap[size];
  uint32_t last = g->q < COLS ? COLS : (g->q + COLS - 1) / COLS * COLS;
  uint32_t mid = g->p + 1 + g->size / 2, n;
  int rows = last / COLS, top = MARGIN + 2 * (FW_CHAR_H + 4), bottom = 4 * (FW_CHAR_H + 5);
  int cell = (w - 2 * MARGIN) / COLS, x, y, room = (h - top - bottom - MARGIN) / 2;
  char buf[160];

  if (room / rows < cell) cell = room / rows;
  if (cell < 1) cell = 1;

  fw_fill(0, 0, w, h, BG);
  if (size == 5)
    snprintf(buf, sizeof buf, "fact 1: 26 is in the middle of the first prime gap "
             "of size 5 between primes 9 and 10");
  else
    snprintf(buf, sizeof buf, "the first prime gap of size %d is between primes %u and %u",
             size, g->index, g->index + 1);
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4,
          "left/right: the first gap of another size   escape: quit", DIM);

  for (n = 1; n <= last; n++) {
    int pad = cell > 6 ? 1 : 0, prime = !comp[n];
    unsigned bg = n == 1 ? ONE : prime ? PRIME : COMP, fg = FG;
    x = MARGIN + (int)((n - 1) % COLS) * cell;
    y = top + (int)((n - 1) / COLS) * cell;
    if (n > g->p && n < g->q) bg = n == mid ? HOT : GAP;
    if (n == mid) fg = DARK;
    fw_fill(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, bg);
    if ((n == g->p || n == g->q) && cell >= 8)
      fw_frame(x + pad, y + pad, cell - 2 * pad, cell - 2 * pad, cell >= 24 ? 2 : 1, EDGE);
    if (cell >= ndigits(n) * FW_CHAR_W + 4 && cell >= FW_CHAR_H + 2) {
      int ty = y + (cell - FW_CHAR_H) / 2;
      snprintf(buf, sizeof buf, "%u", n);
      if (prime && cell >= 2 * FW_CHAR_H + 6) ty = y + cell / 2 - FW_CHAR_H;
      fw_text(x + (cell - ndigits(n) * FW_CHAR_W) / 2, ty, buf, fg);
      if (prime && cell >= 2 * FW_CHAR_H + 6) {
        snprintf(buf, sizeof buf, "#%u", index_of[n]);
        fw_text(x + (cell - (int)strlen(buf) * FW_CHAR_W) / 2, ty + FW_CHAR_H + 1, buf,
                n == g->p || n == g->q ? EDGE : DIM);
      }
    }
  }

  y = top + rows * cell + 20;
  bars(g, MARGIN, y, w - 2 * MARGIN, h - y - bottom - 12);

  y = h - bottom;
  snprintf(buf, sizeof buf, "prime %u is %u, prime %u is %u",
           g->index, g->p, g->index + 1, g->q);
  fw_text(MARGIN, y, buf, EDGE);
  y += FW_CHAR_H + 5;
  if (g->size == 0) {
    fw_text(MARGIN, y, "nothing is between them, so the gap has no middle", FG);
    return;
  }
  snprintf(buf, sizeof buf, "between them %s %d composite%s in a row, the first time "
           "there %s %d:", g->size == 1 ? "is" : "are", size, g->size == 1 ? "" : "s",
           g->size == 1 ? "is" : "are", size);
  fw_text(MARGIN, y, buf, FG);
  y += FW_CHAR_H + 5;
  x = MARGIN + 2 * FW_CHAR_W;
  for (n = g->p + 1; n < g->q && x < w - MARGIN; n++) {
    snprintf(buf, sizeof buf, "%u", n);
    if (n == mid) fw_fill(x - 2, y - 1, ndigits(n) * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, n == mid ? DARK : HOT);
    x += (ndigits(n) + 1) * FW_CHAR_W;
  }
  y += FW_CHAR_H + 5;
  snprintf(buf, sizeof buf, "%u is in the middle", mid);
  fw_text(MARGIN, y, buf, HOT);
}

static int step(int dir)
{
  int s = size;
  do s += s == 0 || (s == 1 && dir < 0) ? dir : 2 * dir;
  while (s >= 0 && s <= MAXSIZE && !have[s]);
  if (s < 0 || s > MAXSIZE) return 0;
  size = s;
  return 1;
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS: return step(1);
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS: return step(-1);
  }
  return 0;
}

int main(int argc, char **argv)
{
  uint32_t n, k = 0;
  int s;

  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 0) {
      fprintf(stderr, "usage: fact01x [size]\n");
      return 2;
    }
    size = v;
  }
  if (!(comp = primegap_sieve(MAXQ)) || !(index_of = calloc(MAXQ + 1, sizeof *index_of))) {
    fputs("fact01x: out of memory\n", stderr);
    return 1;
  }
  for (n = 2; n <= MAXQ; n++)
    if (!comp[n]) index_of[n] = ++k;
  for (s = 0; s <= MAXSIZE; s++)
    have[s] = !primegap_first(s, &gap[s]) && gap[s].q <= MAXQ;
  if (size > MAXSIZE || !have[size]) {
    fprintf(stderr, "fact01x: sizes are 0, or odd from 1 to %d with the first gap "
            "below %d\n", MAXSIZE, MAXQ);
    return 2;
  }
  if (fw_open("twentysix fact 1: the first prime gap of size 5", 1000, 640)) {
    fputs("fact01x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
