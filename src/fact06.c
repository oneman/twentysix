/* fact06.c - fact 6 of doc/facts.txt, as text.
 *
 *   26 = 5 + 6 + 7 + 8 is its only sum of two or more consecutive
 *   positive whole numbers.
 *
 * k numbers in a row from a add up to k x a + k(k - 1)/2, which is
 * k x (first + last) / 2. One of k and first + last is odd and the other
 * even, so each such sum comes from an odd divisor of 2N greater than 1,
 * and the number of sums is the number of odd divisors of N above 1.
 * 26 = 2 x 13 has one, 13: 13 numbers would need to start below 1, so
 * the sum has 4 numbers, 4 x (5 + 8) / 2 = 26.
 *
 *   ./fact06        show it: every way to write 26 as such a sum
 *   ./fact06 N      the same for N (1 to 10^12)
 *   ./fact06 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 1000000000000ULL

/* the odd divisors of n greater than 1 */
static int oddcount(u64 n)
{
  u64 d;
  int c = 0;
  while (n % 2 == 0) n /= 2;
  for (d = 1; d * d <= n; d++)
    if (n % d == 0) c += d * d == n ? 1 : 2;
  return c - 1;
}

/* every run of k >= 2 numbers from a >= 1 adding up to n, by k */
static int sums(u64 n, int print)
{
  u64 k, found = 0;
  for (k = 2; k * (k + 1) / 2 <= n; k++) {
    u64 rest = n - k * (k - 1) / 2, a, b;
    if (rest % k) continue;
    a = rest / k;
    b = a + k - 1;
    found++;
    if (!print) continue;
    printf("  %3llu numbers:  %llu = ", k, n);
    if (k <= 8) {
      u64 i;
      for (i = a; i <= b; i++) printf(i == a ? "%llu" : " + %llu", i);
    } else {
      printf("%llu + %llu + ... + %llu", a, a + 1, b);
    }
    printf("   (%llu x (%llu + %llu) / 2)\n", k, a, b);
  }
  return (int)found;
}

static int check(void)
{
  /* add up every run by brute force */
  unsigned a, b, s, runs = 0, ok = 0;
  for (a = 1; a <= 26; a++)
    for (b = a + 1, s = a; b <= 26 && s < 26; b++) {
      s += b;
      if (s == 26) { runs++; ok = a == 5 && b == 8; }
    }
  return !(runs == 1 && ok && sums(26, 0) == 1 && oddcount(26) == 1);
}

int main(int argc, char **argv)
{
  u64 n = 26, odd;
  int k, twos = 0;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long long a = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || argv[1][0] == '-' || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact06 [-c] [N]   (N from 1 to 10^12)\n");
      return 2;
    }
    n = a;
  }
  if (n == 26)
    printf("fact 6: 26 = 5 + 6 + 7 + 8 is its only sum of two or more consecutive "
           "positive whole numbers\n\n");
  printf("%llu as a sum of two or more consecutive positive whole numbers:\n\n", n);
  k = sums(n, 1);
  if (!k) printf("  none\n");
  for (odd = n; odd % 2 == 0; odd /= 2) twos++;
  printf("\n%d way%s. %llu = 2^%d x %llu, and the odd part %llu has %d divisor%s "
         "above 1: one sum for each\n", k, k == 1 ? "" : "s", n,
         twos, odd, odd, oddcount(n), oddcount(n) == 1 ? "" : "s");
  if (!k) printf("(only the powers of 2 have no such sum)\n");
  return 0;
}
