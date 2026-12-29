/* fact61.c - fact 61 of doc/facts.txt, as text.
 *
 *   The first and second 26 in pi start at positions 7 and 22 (fact 56),
 *   and 22/7 is the first approximation of pi after 3 itself.
 *
 * Positions count the 3 as 1. No other pair of digits comes near: the
 * next closest is 64, at 23 and 70, which gives 3.043. The check also
 * goes through the strings of one and of three digits. doc/facts.txt says
 * the same of strings of up to 6 digits in the first million digits; that
 * was a separate search, on the output of ./digits -n 1000000.
 *
 *   ./fact61        show it: the digits with the two 26s marked, and the
 *                   ten pairs whose positions come closest to pi
 *   ./fact61 N      the pair that is Nth closest (N from 1 to 100)
 *   ./fact61 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "piratio.h"

#define NCHECK 10000            /* every string of 3 digits has come twice by position 9700 */

/* the first fractions for pi: its continued fraction cut off */
static const int frac[4][2] = { { 3, 1 }, { 22, 7 }, { 333, 106 }, { 355, 113 } };

static int check(void)
{
  static unsigned char p[NCHECK + 1];
  static int first[1000], second[1000];
  int d, i, k, len, m, v;

  if (pr[0].v != 26 || pr[0].a != 7 || pr[0].b != 22) return 1;
  if (pr[1].v != 64 || pr[1].a != 23 || pr[1].b != 70) return 1;
  /* no fraction with a denominator up to 56 is closer than 22/7 */
  for (d = 1; d <= 56; d++)
    if (d % 7 && fabs(floor(d * PR_PI + 0.5) / d - PR_PI) <= pr[0].off) return 1;
  /* strings of 1, 2 and 3 digits: of these four fractions only 26 gives
   * 22/7 and only 97 gives 3 */
  if (pi_digits(p + 1, NCHECK)) return 1;
  for (len = 1, m = 10; len <= 3; len++, m *= 10) {
    if (pi_twice(p, NCHECK, len, first, second) != m) return 1;
    for (v = 0; v < m; v++)
      for (i = 0; i < 4; i++) {
        k = second[v] * frac[i][1] == first[v] * frac[i][0];
        if (k != (len == 2 && ((i == 1 && v == 26) || (i == 0 && v == 97)))) return 1;
      }
  }
  return 0;
}

/* the first 40 digits with a line under them marking the two 26s */
static void show(void)
{
  int k;
  printf("  ");
  for (k = 1; k <= 40; k++) printf(k == 1 ? "%d." : "%d", pr_dig[k]);
  printf("...\n  ");
  for (k = 1; k <= 23; k++)
    printf("%s%c", k == 2 ? " " : "", k == 7 || k == 8 || k == 22 || k == 23 ? '^' : ' ');
  printf("\n         7              22\n");
}

int main(int argc, char **argv)
{
  int i, n;

  if (pr_init()) { fprintf(stderr, "fact61: out of memory\n"); return 1; }
  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    n = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 1 || n > 100) {
      fprintf(stderr, "usage: fact61 [-c] [N]   (N from 1 to 100)\n");
      return 2;
    }
    n--;
    printf("number %d of the 100 pairs: %02d starts at positions %d and %d in pi,\n"
           "and %d/%d = %.6f, which is %.6f %s pi\n", n + 1, pr[n].v, pr[n].a, pr[n].b,
           pr[n].b, pr[n].a, pr[n].ratio, pr[n].off, pr[n].ratio > PR_PI ? "above" : "below");
    return 0;
  }
  printf("fact 61: the first and second 26 in pi start at positions 7 and 22, and\n"
         "22/7 is the first approximation of pi after 3 itself\n\n");
  show();
  printf("\n  22/7 = %.6f...\n  pi   = %.6f...\n\n", 22 / 7.0 - 5e-7, PR_PI - 5e-7);
  printf("Positions count the 3 as 1. The pairs of digits whose second position\n"
         "divided by the first comes closest to pi:\n\n"
         "  pair   positions    ratio    off by\n");
  for (i = 0; i < 10; i++)
    printf("   %02d   %3d and %3d   %.4f   %.4f%s\n", pr[i].v, pr[i].a, pr[i].b, pr[i].ratio, pr[i].off,
           pr[i].v == 26 ? "   22/7" : pr[i].v == 97 ? "   exactly 3" : "");
  return 0;
}
