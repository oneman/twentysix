/* fact59.c - fact 59 of doc/facts.txt, as text.
 *
 *   26 is the largest number that needs six hexagonal numbers to add up
 *   to it, 1 + 1 + 6 + 6 + 6 + 6. The only other one is 11.
 *
 * Why 26 needs six: one part has to be 1, 6 or 15, and what is left, 25,
 * 20 or 11, needs five, five and six more. Legendre proved that four are
 * enough above 1791, so looking at every number up to there is a proof.
 *
 *   ./fact59        show it: why 26 needs six, and how many numbers need
 *                   one, two, ... six
 *   ./fact59 N      the shortest sums of hexagonal numbers for N (1 to
 *                   10^6)
 *   ./fact59 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <string.h>

#include "hexnum.h"

#define MAXN 1000000
#define SHOW 20

static int part[8], shown;

/* every sum of c hexagonal numbers, none above the kth, that makes n,
 * after the i parts already chosen: prints the first SHOW of them and
 * returns how many (it stops looking once past SHOW) */
static int ways(int n, int c, int k, int i, int total, int print)
{
  int found = 0, j;
  if (!c) {
    if (n) return 0;
    if (print && shown++ < SHOW) {
      printf("  %d =", total);
      for (j = i - 1; j >= 0; j--) printf("%s %d", j == i - 1 ? "" : " +", part[j]);
      putchar('\n');
    }
    return 1;
  }
  for (; k >= 1 && found <= SHOW; k--) {
    int h = hx_num(k);
    if (h > n) continue;
    if ((long)h * c < n) break;
    if (hx_few[n - h] > c - 1) continue;
    part[i] = h;
    found += ways(n - h, c - 1, k, i + 1, total, print);
  }
  return found;
}

static int root(int n) { int k = 1; while (hx_num(k + 1) <= n) k++; return k; }

static int check(void)
{
  int n, six = 0, more = 0, last = 0;
  if (hx_init(HX_LEGENDRE)) return 1;
  for (n = 1; n <= HX_LEGENDRE; n++) {
    if (hx_few[n] == 6) { six++; last = n; }
    more += hx_few[n] > 6;
  }
  return !(six == 2 && !more && hx_few[11] == 6 && last == 26 &&
           ways(26, 6, root(26), 0, 26, 0) == 1 && 1 + 1 + 6 + 6 + 6 + 6 == 26);
}

int main(int argc, char **argv)
{
  int n = 26, k, c, w;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact59 [-c] [N]   (N from 1 to 10^6)\n");
      return 2;
    }
    n = (int)a;
  }
  if (hx_init(n > HX_LEGENDRE ? n : HX_LEGENDRE)) { fprintf(stderr, "fact59: out of memory\n"); return 1; }
  if (n == 26)
    printf("fact 59: 26 is the largest number that needs six hexagonal numbers to add up\n"
           "to it, 1 + 1 + 6 + 6 + 6 + 6; the only other one is 11\n\n"
           "the hexagonal numbers are k (2k - 1): 1 6 15 28 45 66 91 120 153 190 ...\n\n");
  c = hx_few[n];
  printf("%d needs %d hexagonal number%s:\n\n", n, c, c == 1 ? "" : "s");
  w = ways(n, c, root(n), 0, n, 1);
  if (w > SHOW) printf("  ... and more\n");
  else printf("\n%d way%s\n", w, w == 1 ? "" : "s");
  if (n != 26) return 0;

  printf("\nwhy no fewer: one part must be 1, 6 or 15 (the next, 28, is too big), and the\n"
         "rest must make what is left\n\n");
  for (k = 1; hx_num(k) <= n; k++)
    printf("  %d - %2d = %2d, which needs %d\n", n, hx_num(k), n - hx_num(k), hx_few[n - hx_num(k)]);

  printf("\nhow many of the numbers from 1 to %d need\n\n", HX_LEGENDRE);
  for (c = 1; c <= 6; c++) {
    int count = 0, last = 0;
    for (k = 1; k <= HX_LEGENDRE; k++) if (hx_few[k] == c) { count++; last = k; }
    printf("  %d  %5d", c, count);
    if (c == 5) printf("   the last is %d", last);
    if (c == 6) printf("   11 and 26");
    putchar('\n');
  }
  printf("\nand four are enough for every number above %d (Legendre, 1830)\n", HX_LEGENDRE);
  return 0;
}
