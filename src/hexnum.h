/* hexnum.h - sums of hexagonal numbers, for facts 59 and 60.
 *
 * The hexagonal numbers are k (2k - 1): 1 6 15 28 45 66 91 ... hx_init
 * finds, for every n up to a limit, the fewest of them that add up to n
 * (the same one may be used again): one more than the fewest for n - h,
 * for the best hexagonal number h.
 */
#ifndef HEXNUM_H
#define HEXNUM_H

#include <stdlib.h>

/* Legendre proved in 1830 that four are enough for every number above
 * this, so a search up to here settles which numbers need more. */
#define HX_LEGENDRE 1791

static unsigned char *hx_few;   /* hx_few[n]: the fewest that make n */

static inline int hx_num(int k) { return k * (2 * k - 1); }

static inline int hx_init(int max)
{
  int n, k, h;
  if (!(hx_few = malloc((size_t)max + 1))) return -1;
  hx_few[0] = 0;
  for (n = 1; n <= max; n++) {
    int best = 255;
    for (k = 1; (h = hx_num(k)) <= n && best > 1; k++)
      if (hx_few[n - h] + 1 < best) best = hx_few[n - h] + 1;
    hx_few[n] = (unsigned char)best;
  }
  return 0;
}

/* a shortest sum for n, smallest first, into part[]; returns how many */
static inline int hx_sum(int n, int *part)
{
  int c = hx_few[n], i, k;
  for (i = c - 1; i >= 0; i--) {
    for (k = 1; hx_num(k + 1) <= n; k++) ;
    while (hx_few[n - hx_num(k)] != i) k--;
    n -= part[i] = hx_num(k);
  }
  /* the largest that works is taken each time, so they come out in order
   * except where a larger one only fits later: sort them */
  for (i = 1; i < c; i++)
    for (k = i; k > 0 && part[k - 1] > part[k]; k--) {
      int t = part[k]; part[k] = part[k - 1]; part[k - 1] = t;
    }
  return c;
}

#endif
