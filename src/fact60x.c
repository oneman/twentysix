/* fact60x.c - fact 60 of doc/facts.txt, in an X window.
 *
 *   26 is one of only 13 numbers that four hexagonal numbers cannot add
 *   up to: 5 10 11 20 25 26 38 39 54 65 70 114 130.
 *
 *   ./fact60x       the numbers from 1 to 156 in rows of 26, with the 13
 *                   lit and the hexagonal numbers framed, and under them
 *                   26 as a shortest sum, drawn in dots
 *   ./fact60x N     the Nth of the 13 instead (1 to 13; 26 is the 6th)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"
#include "hexnum.h"
#include "hexfig.h"

#define COLS 26
#define ROWS 6
#define MAXN 13

static int n = 6, hard[MAXN];

static void draw(int w, int h)
{
  int part[8], v = hard[n - 1], c = hx_sum(v, part), top, cw, ch, i, y;
  char buf[160];

  if (v == 26)
    snprintf(buf, sizeof buf, "fact 60: 26 is one of only 13 numbers that four hexagonal "
             "numbers cannot add up to");
  else
    snprintf(buf, sizeof buf, "%d is number %d of the 13 that four hexagonal numbers cannot "
             "add up to", v, n);
  top = fx_head(w, h, buf, "left/right: the one before or after   escape or q: quit");
  cw = (w - 2 * MARGIN) / COLS;
  ch = (h / 2 - top) / ROWS;
  if (ch > cw) ch = cw;
  for (i = 1; i <= COLS * ROWS; i++) {
    int x = MARGIN + (i - 1) % COLS * cw, few = hx_few[i];
    y = top + (i - 1) / COLS * ch;
    fw_fill(x + 2, y + 2, cw - 4, ch - 4, i == v ? HOT : few > 4 ? BROWN : ONE);
    if (few == 1) fw_frame(x + 2, y + 2, cw - 4, ch - 4, 2, BLUEFG);
    snprintf(buf, sizeof buf, "%d", i);
    fx_ctext(x, y + (ch - FW_CHAR_H) / 2, cw, buf,
             i == v ? DARK : few > 4 ? FG : few == 1 ? BLUEFG : DIM);
  }
  y = top + ROWS * ch + 12;
  fw_text(MARGIN, y, "framed: the hexagonal numbers   lit: needs five of them, or six (11 and "
          "26)   the rest: four or fewer", DIM);
  y += 2 * FW_CHAR_H;
  snprintf(buf, sizeof buf, "%d needs %d:", v, c);
  fw_text(MARGIN, y, buf, HOT);
  y += FW_CHAR_H + 14;
  hf_row(MARGIN, y, w - 2 * MARGIN, h - y - MARGIN - 2 * FW_CHAR_H, part, c, 80, BLUE,
         v == 26 ? HOT : BLUEFG, FG);
  fw_text(MARGIN, h - MARGIN - FW_CHAR_H, "every number up to 1791 was tried, and above it four "
          "are always enough (Legendre, 1830)", DIM);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (r <= 0) return r;
  if (n + step < 1 || n + step > MAXN) return 0;
  n += step;
  return 1;
}

int main(int argc, char **argv)
{
  int i, c = 0;
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact60x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (hx_init(HX_LEGENDRE)) { fprintf(stderr, "fact60x: out of memory\n"); return 1; }
  for (i = 1; i <= HX_LEGENDRE && c < MAXN; i++) if (hx_few[i] > 4) hard[c++] = i;
  if (fx_open("fact60x", "twentysix fact 60: four hexagonal numbers are not enough")) return 1;
  fw_run(draw, key);
  return 0;
}
