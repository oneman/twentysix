/* fact59x.c - fact 59 of doc/facts.txt, in an X window.
 *
 *   26 is the largest number that needs six hexagonal numbers to add up
 *   to it, 1 + 1 + 6 + 6 + 6 + 6. The only other one is 11.
 *
 *   ./fact59x       26 dots as six hexagonal numbers, each drawn as
 *                   nested hexagons, and under them what is left of 26
 *                   after taking away 1, 6 or 15, with how many more
 *                   hexagonal numbers that needs: never fewer than five
 *   ./fact59x N     the same for N (1 to 200)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"
#include "hexnum.h"
#include "hexfig.h"

#define MAXN 200
#define SQ 22

static int n = 26;

static void draw(int w, int h)
{
  int part[8], sub[8], c = hx_sum(n, part), top, y, k, i, sx;
  char buf[160];

  if (n == 26)
    snprintf(buf, sizeof buf, "fact 59: 26 is the largest number that needs six hexagonal "
             "numbers to add up to it; the only other one is 11");
  else
    snprintf(buf, sizeof buf, "%d needs %d hexagonal number%s", n, c, c == 1 ? "" : "s");
  top = fx_head(w, h, buf, "left/right: the number before or after   escape or q: quit");
  fw_text(MARGIN, top, "the hexagonal numbers are the dots in nested hexagons that share a "
          "corner: 1 6 15 28 45 66 91 120 153 190 ...", DIM);
  top += 2 * FW_CHAR_H;
  hf_row(MARGIN, top, w - 2 * MARGIN, h / 2 - top - 2 * FW_CHAR_H, part, c, 80, BLUE,
         n == 26 ? HOT : BLUEFG, FG);

  y = h / 2;
  snprintf(buf, sizeof buf, "take one hexagonal number away from %d, and the rest needs", n);
  fw_text(MARGIN, y, buf, DIM);
  y += FW_CHAR_H + 14;
  for (k = 1; hx_num(k) <= n; k++) {
    int left = n - hx_num(k), few = hx_few[left], best = few == c - 1;
    snprintf(buf, sizeof buf, "%3d - %3d = %3d", n, hx_num(k), left);
    fw_text(MARGIN, y, buf, best ? FG : DIM);
    sx = MARGIN + 17 * FW_CHAR_W;
    for (i = 0; i < few; i++)
      fw_fill(sx + i * (SQ + 6), y + 1, SQ, SQ, best ? BLUEFG : CELL);
    snprintf(buf, sizeof buf, "%d", few);
    fw_text(sx + 6 * (SQ + 6) + FW_CHAR_W, y, buf, best ? BLUEFG : DIM);
    if (left) {
      int len = 0;
      hx_sum(left, sub);
      for (i = 0; i < few; i++)
        len += snprintf(buf + len, sizeof buf - len, "%s%d", i ? " + " : "", sub[i]);
      fw_text(sx + 6 * (SQ + 6) + 5 * FW_CHAR_W, y, buf, best ? FG : DIM);
    }
    y += FW_CHAR_H + 10;
  }
  y += 10;
  snprintf(buf, sizeof buf, "so the fewest for %d is %d + 1 = %d", n, c - 1, c);
  fw_text(MARGIN, y, buf, n == 26 ? HOT : FG);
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
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) { fprintf(stderr, "usage: fact59x [N]   (N from 1 to %d)\n", MAXN); return 2; }
  }
  if (hx_init(MAXN)) { fprintf(stderr, "fact59x: out of memory\n"); return 1; }
  if (fx_open("fact59x", "twentysix fact 59: 26 needs six hexagonal numbers")) return 1;
  fw_run(draw, key);
  return 0;
}
