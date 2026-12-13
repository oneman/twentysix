/* fact07.c - fact 7 of doc/facts.txt, as text.
 *
 *   26 = 1^2 + 5^2 is its only sum of two squares, and 26 = 1^2 + 3^2 +
 *   4^2 is its only sum of three nonzero squares.
 *
 * Order does not count (5^2 + 1^2 is the same sum). A second check of
 * the two squares: the number of ways to write n as x^2 + y^2 with x, y
 * any whole numbers, signs and order counting, is 4 x (d1 - d3), where
 * d1 and d3 count the divisors of n that leave 1 and 3 over when divided
 * by 4 (Jacobi). For 26 the divisors 1, 2, 13, 26 give 4 x (2 - 0) = 8:
 * (+-1, +-5) and (+-5, +-1).
 *
 *   ./fact07        show it: every sum of two squares and of three
 *                   nonzero squares that makes 26
 *   ./fact07 N      the same for N (1 to 10^7)
 *   ./fact07 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 10000000L
#define SHOW 40

static long isqrt(long v)
{
  long r = 0, b = 1L << 15;
  for (; b; b >>= 1)
    if ((r + b) * (r + b) <= v) r += b;
  return r;
}

static int issq(long v) { long r = isqrt(v); return r * r == v; }

/* sums of two squares 0 <= a <= b */
static int two(long n, int print)
{
  long a, c = 0;
  for (a = 0; 2 * a * a <= n; a++) {
    long r = n - a * a;
    if (!issq(r)) continue;
    c++;
    if (print && c <= SHOW)
      printf("  %ld = %ld^2 + %ld^2 = %ld + %ld%s\n", n, a, isqrt(r), a * a, r,
             a ? "" : "   (0^2: a square itself)");
  }
  return (int)c;
}

/* sums of three nonzero squares 1 <= a <= b <= c */
static int three(long n, int print)
{
  long a, b, k = 0;
  for (a = 1; 3 * a * a <= n; a++)
    for (b = a; a * a + 2 * b * b <= n; b++) {
      long r = n - a * a - b * b;
      if (!issq(r)) continue;
      k++;
      if (print && k <= SHOW)
        printf("  %ld = %ld^2 + %ld^2 + %ld^2 = %ld + %ld + %ld\n", n, a, b, isqrt(r),
               a * a, b * b, r);
    }
  return (int)k;
}

static int check(void)
{
  /* Jacobi: ordered signed pairs = 4 x (d1 - d3) */
  int d, d1 = 0, d3 = 0, x, y, z, pairs = 0, triples = 0;
  for (d = 1; d <= 26; d++)
    if (26 % d == 0) { if (d % 4 == 1) d1++; if (d % 4 == 3) d3++; }
  for (x = -6; x <= 6; x++)
    for (y = -6; y <= 6; y++) pairs += x * x + y * y == 26;
  /* ordered positive triples: 1, 3, 4 in its 6 orders and nothing else */
  for (x = 1; x <= 5; x++)
    for (y = 1; y <= 5; y++)
      for (z = 1; z <= 5; z++) triples += x * x + y * y + z * z == 26;
  return !(pairs == 8 && 4 * (d1 - d3) == 8 && triples == 6 &&
           two(26, 0) == 1 && three(26, 0) == 1);
}

int main(int argc, char **argv)
{
  long n = 26;
  int k2, k3;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact07 [-c] [N]   (N from 1 to 10^7)\n");
      return 2;
    }
    n = a;
  }
  if (n == 26)
    printf("fact 7: 26 = 1^2 + 5^2 is its only sum of two squares, and 26 = 1^2 + 3^2 "
           "+ 4^2 its only sum of three nonzero squares\n\n");
  printf("%ld as a sum of two squares:\n\n", n);
  k2 = two(n, 1);
  if (!k2) printf("  none\n");
  if (k2 > SHOW) printf("  ...\n");
  {
    long d, d1 = 0, d3 = 0;
    for (d = 1; d * d <= n; d++) {
      if (n % d) continue;
      d1 += d % 4 == 1; d3 += d % 4 == 3;
      if (d * d != n) { d1 += n / d % 4 == 1; d3 += n / d % 4 == 3; }
    }
    printf("\n%d way%s. With signs and order there are 4 x (d1 - d3) = 4 x (%ld - %ld) = %ld pairs (x, y),\n"
           "where d1 and d3 count the divisors of %ld that are 1 and 3 more than a multiple of 4\n",
           k2, k2 == 1 ? "" : "s", d1, d3, 4 * (d1 - d3), n);
  }
  printf("\n%ld as a sum of three nonzero squares:\n\n", n);
  k3 = three(n, 1);
  if (!k3) {
    long m = n;
    printf("  none");
    while (m % 4 == 0) m /= 4;
    if (m % 8 == 7) printf(": %ld is 4^k x (8m + 7), which no three squares make", n);
    printf("\n");
  }
  if (k3 > SHOW) printf("  ...\n");
  printf("\n%d way%s\n", k3, k3 == 1 ? "" : "s");
  return 0;
}
