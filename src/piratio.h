/* piratio.h - the pairs of digits in pi by how close (where the second
 * copy starts) / (where the first copy starts) comes to pi, for fact 61.
 *
 * pr_init() finds where each of the 100 pairs first and second starts, by
 * position (the 3 is position 1), and sorts them: pr[0] is the closest.
 * All of them have come twice by position 654.
 */
#ifndef PIRATIO_H
#define PIRATIO_H

#include <math.h>
#include <stdlib.h>

#include "pi.h"

#define PR_PI   3.14159265358979323846
#define PR_NDIG 1000

typedef struct { int v, a, b; double ratio, off; } pr_pair;     /* off = |ratio - pi| */

static unsigned char pr_dig[PR_NDIG + 1];       /* pr_dig[k] is the digit at position k */
static pr_pair pr[100];

static int pr_cmp(const void *x, const void *y)
{
  const pr_pair *p = x, *q = y;
  return p->off < q->off ? -1 : p->off > q->off ? 1 : p->v - q->v;
}

/* returns 0, or -1 if out of memory */
static int pr_init(void)
{
  int first[100], second[100], v;
  if (pi_digits(pr_dig + 1, PR_NDIG)) return -1;
  if (pi_twice(pr_dig, PR_NDIG, 2, first, second) != 100) return -1;
  for (v = 0; v < 100; v++) {
    pr[v].v = v;
    pr[v].a = first[v];
    pr[v].b = second[v];
    pr[v].ratio = (double)second[v] / first[v];
    pr[v].off = fabs(pr[v].ratio - PR_PI);
  }
  qsort(pr, 100, sizeof *pr, pr_cmp);
  return 0;
}

#endif
