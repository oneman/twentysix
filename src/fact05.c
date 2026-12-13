/* fact05.c - fact 5 of doc/facts.txt, as text.
 *
 *   26 = 2 x 13 has the divisors 1, 2, 13 and 26: sigma(26) = 42 < 52,
 *   so 26 is deficient; its aliquot sum is 16; phi(26) = 12.
 *
 * sigma(n) is the sum of all the divisors of n, the aliquot sum s(n) =
 * sigma(n) - n the sum of the proper ones. n is deficient if s(n) < n
 * (sigma(n) < 2n), perfect if s(n) = n and abundant if s(n) > n. phi(n)
 * counts the numbers from 1 to n with no factor in common with n; for
 * 26 they are the odd numbers other than 13.
 *
 *   ./fact05        show it: divisors, sigma, aliquot sum, the kind,
 *                   phi and the numbers coprime to 26
 *   ./fact05 N      the same for N (1 to 10^12; coprimes listed to 500)
 *   ./fact05 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 1000000000000ULL
#define LISTMAX 500

static u64 gcd(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }

/* the divisors of n in increasing order; returns how many */
static int divisors(u64 n, u64 *d)
{
  int lo = 0, hi = 0, i;
  u64 k, big[8192];
  for (k = 1; k * k <= n; k++)
    if (n % k == 0) {
      d[lo++] = k;
      if (k * k != n) big[hi++] = n / k;
    }
  for (i = hi - 1; i >= 0; i--) d[lo++] = big[i];
  return lo;
}

/* sigma and phi from the prime factorization, as a second way */
static void byprimes(u64 n, u64 *sigma, u64 *phi)
{
  u64 p, s = 1, f = n;
  for (p = 2; p * p <= n; p++) {
    u64 pk = 1, sum = 1;
    if (n % p) continue;
    while (n % p == 0) { n /= p; pk *= p; sum += pk; }
    s *= sum;
    f = f / p * (p - 1);
  }
  if (n > 1) { s *= n + 1; f = f / n * (n - 1); }
  *sigma = s;
  *phi = f;
}

static void factors(u64 n)
{
  u64 p;
  int first = 1;
  for (p = 2; p * p <= n; p++) {
    int e = 0;
    while (n % p == 0) { n /= p; e++; }
    if (!e) continue;
    printf(first ? "%llu" : " x %llu", p);
    if (e > 1) printf("^%d", e);
    first = 0;
  }
  if (n > 1) printf(first ? "%llu" : " x %llu", n);
  else if (first) printf("1");
}

static int check(void)
{
  u64 d[64], sum = 0, sigma, phi, k, cop = 0;
  int nd = divisors(26, d), i;
  for (i = 0; i < nd; i++) sum += d[i];
  byprimes(26, &sigma, &phi);
  for (k = 1; k <= 26; k++) cop += gcd(k, 26) == 1;
  return !(nd == 4 && d[0] == 1 && d[1] == 2 && d[2] == 13 && d[3] == 26 &&
           sum == 42 && sigma == 42 && sum < 2 * 26 && sum - 26 == 16 &&
           phi == 12 && cop == 12);
}

int main(int argc, char **argv)
{
  static u64 d[16384];
  u64 n = 26, sum = 0, sigma, phi, k;
  int nd, i, col;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long long a = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || argv[1][0] == '-' || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact05 [-c] [N]   (N from 1 to 10^12)\n");
      return 2;
    }
    n = a;
  }
  nd = divisors(n, d);
  byprimes(n, &sigma, &phi);
  if (n == 26)
    printf("fact 5: 26 = 2 x 13 is deficient: sigma(26) = 42 < 52, aliquot sum 16, "
           "phi(26) = 12\n\n");
  printf("%llu = ", n);
  factors(n);
  printf("\n\n%d divisor%s:", nd, nd == 1 ? "" : "s");
  for (i = 0, col = 12; i < nd; i++) {
    if (col > 70) { printf("\n "); col = 1; }
    col += printf(" %llu", d[i]);
    sum += d[i];
  }
  printf("\n\nsigma(%llu) = ", n);
  for (i = 0; i < nd && nd <= 16; i++) printf(i ? " + %llu" : "%llu", d[i]);
  printf("%s%llu\n", nd <= 16 ? " = " : "", sum);
  printf("aliquot sum s(%llu) = sigma(%llu) - %llu = %llu, the sum of the proper divisors\n",
         n, n, n, sum - n);
  if (sum != sigma) printf("(sigma from the primes is %llu: they disagree!)\n", sigma);
  if (sum - n < n)
    printf("%llu < %llu, so %llu is deficient (sigma %llu < 2n = %llu), short by %llu\n",
           sum - n, n, n, sum, 2 * n, n - (sum - n));
  else if (sum - n == n)
    printf("%llu = %llu, so %llu is perfect (sigma = 2n = %llu)\n", sum - n, n, n, sum);
  else
    printf("%llu > %llu, so %llu is abundant (sigma %llu > 2n = %llu), over by %llu\n",
           sum - n, n, n, sum, 2 * n, sum - 2 * n);

  printf("\nphi(%llu) = %llu", n, phi);
  if (n > 1) {
    printf(" = %llu", n);
    for (k = 2, sum = n; k * k <= sum; k++)
      if (sum % k == 0) { printf(" x (1 - 1/%llu)", k); while (sum % k == 0) sum /= k; }
    if (sum > 1) printf(" x (1 - 1/%llu)", sum);
  }
  printf("\n");
  if (n <= LISTMAX) {
    printf("\nthe numbers from 1 to %llu with no factor in common with %llu:\n\n ", n, n);
    for (k = 1, col = 1, sum = 0; k <= n; k++)
      if (gcd(k, n) == 1) {
        if (col > 66) { printf("\n "); col = 1; }
        col += printf(" %llu", k);
        sum++;
      }
    printf("\n\n%llu of them%s\n", sum, sum == phi ? "" : " (not phi: they disagree!)");
  }
  return 0;
}
