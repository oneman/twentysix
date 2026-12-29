/* fact60.c - fact 60 of doc/facts.txt, as text.
 *
 *   26 is one of only 13 numbers that four hexagonal numbers cannot add
 *   up to: 5 10 11 20 25 26 38 39 54 65 70 114 130.
 *
 * "Four" is at most four, and the same one may be used again. Legendre
 * proved that four are enough for every number above 1791, so looking at
 * every number up to there is a proof that the list is complete.
 *
 *   ./fact60        show it: the 13 numbers, each with a shortest sum
 *   ./fact60 N      look for them up to N instead of 1791 (to 10^6)
 *   ./fact60 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <string.h>

#include "hexnum.h"

#define MAXN 1000000

static int check(void)
{
  static const int want[13] = { 5, 10, 11, 20, 25, 26, 38, 39, 54, 65, 70, 114, 130 };
  int n, c = 0;
  if (hx_init(HX_LEGENDRE)) return 1;
  for (n = 1; n <= HX_LEGENDRE; n++) {
    if (hx_few[n] <= 4) continue;
    if (c == 13 || want[c] != n) return 1;
    c++;
  }
  return c != 13;
}

int main(int argc, char **argv)
{
  int max = HX_LEGENDRE, n, c = 0, i, k, part[8];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact60 [-c] [N]   (N from 1 to 10^6)\n");
      return 2;
    }
    max = (int)a;
  }
  if (hx_init(max)) { fprintf(stderr, "fact60: out of memory\n"); return 1; }
  if (argc < 2)
    printf("fact 60: 26 is one of only 13 numbers that four hexagonal numbers cannot add\n"
           "up to\n\n"
           "the hexagonal numbers are k (2k - 1): 1 6 15 28 45 66 91 120 153 190 ...\n\n");
  printf("the numbers up to %d that need more than four:\n\n", max);
  for (n = 1; n <= max; n++) {
    if (hx_few[n] <= 4) continue;
    k = hx_sum(n, part);
    printf("%4d.  %3d  needs %d:  ", ++c, n, k);
    for (i = 0; i < k; i++) printf("%s%d", i ? " + " : "", part[i]);
    printf("%s\n", n == 26 ? "   <- 26" : "");
  }
  printf("\n%d number%s%s\n", c, c == 1 ? "" : "s",
         max >= HX_LEGENDRE ? ", and no more: Legendre proved in 1830 that four are enough\n"
         "for every number above 1791" : "");
  return 0;
}
