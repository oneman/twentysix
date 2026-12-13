/* fact33.c - fact 33 of doc/facts.txt, as text.
 *
 *   26 is the 11th Ulam number.
 *
 * The Ulam numbers start 1, 2, and each next one is the smallest number
 * that is the sum of two different earlier Ulam numbers in exactly one
 * way: 1 2 3 4 6 8 11 13 16 18 26 28 36 38 47 ... 26 = 8 + 18 and no
 * other pair; 19 to 25 each have no way or more than one.
 *
 *   ./fact33        show it: the first 11 with the one sum that makes
 *                   each, and every number from 19 to 26 with its sums
 *   ./fact33 N      the first N Ulam numbers (1 to 10000)
 *   ./fact33 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 10000

static int u[MAXN + 1];

/* the ways v is a sum of two different numbers among the first n */
static int ways(int v, int n, int *a, int *b)
{
  int i = 0, j = n - 1, k = 0;
  while (i < j) {
    int s = u[i] + u[j];
    if (s == v) { if (!k) { *a = u[i]; *b = u[j]; } k++; i++; j--; }
    else if (s < v) i++;
    else j--;
  }
  return k;
}

static int ulam(int count)
{
  int n = 2, v, a, b;
  u[0] = 1; u[1] = 2;
  for (v = 3; n < count; v++)
    if (ways(v, n, &a, &b) == 1) u[n++] = v;
  return n;
}

static int check(void)
{
  static const int first[11] = { 1, 2, 3, 4, 6, 8, 11, 13, 16, 18, 26 };
  int a, b;
  ulam(11);
  return !(!memcmp(u, first, sizeof first) && ways(26, 10, &a, &b) == 1 && a == 8 && b == 18);
}

int main(int argc, char **argv)
{
  int n = 11, i, v, a = 0, b = 0, k;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > MAXN) {
      fprintf(stderr, "usage: fact33 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
  }
  ulam(n < 11 ? 11 : n);
  if (n == 11) printf("fact 33: 26 is the 11th Ulam number\n\n"
                      "each Ulam number after 1 and 2 is the smallest number that is the sum\n"
                      "of two different earlier ones in exactly one way\n\n");
  printf("  Ulam    value\n");
  for (i = 0; i < n; i++) {
    if (n > 60 && i >= 20 && i < n - 20) {
      if (i == 20) printf("  ...\n");
      continue;
    }
    printf("%6d %8d", i + 1, u[i]);
    if (i >= 2 && ways(u[i], i, &a, &b) == 1) printf("   = %d + %d", a, b);
    putchar('\n');
  }
  if (n == 11) {
    printf("\nwhy 19 to 25 are passed over (sums of two different ones among 1 to 18):\n\n");
    for (v = 19; v <= 26; v++) {
      int len = printf("  %d:", v), j;
      k = 0;
      for (i = 0; i < 10; i++)
        for (j = i + 1; j < 10; j++)
          if (u[i] + u[j] == v) { len += printf(" %d+%d", u[i], u[j]); k++; }
      printf("%*s %s\n", len < 34 ? 34 - len : 0, "",
             k == 1 ? "one way: the 11th Ulam number" : k ? "more than one way" : "no way");
    }
  }
  return 0;
}
