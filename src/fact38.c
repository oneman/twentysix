/* fact38.c - fact 38 of doc/facts.txt, as text.
 *
 *   A regular 26-gon cannot be drawn with compass and straightedge.
 *
 * Gauss and Wantzel: a regular n-gon can be constructed exactly when n
 * is a power of 2 times distinct Fermat primes, primes of the form
 * 2^(2^k) + 1: 3, 5, 17, 257, 65537. Equally, when phi(n) is a power of
 * 2. 26 = 2 x 13 and 13 is not a Fermat prime (13 - 1 = 12 is not a
 * power of 2), so phi(26) = 12 is not a power of 2 either.
 *
 *   ./fact38        show it: n from 3 to 40, which can be drawn and why
 *   ./fact38 N      whether the regular N-gon can be drawn (3 to 10^9)
 *   ./fact38 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long phi(unsigned long n)
{
  unsigned long r = n, p;
  for (p = 2; p * p <= n; p++)
    if (n % p == 0) { while (n % p == 0) n /= p; r -= r / p; }
  if (n > 1) r -= r / n;
  return r;
}

static int pow2(unsigned long v) { return v && !(v & (v - 1)); }

/* 1 if n is a power of 2 times distinct Fermat primes; why gets the odd
 * part's trouble, if any */
static int gauss(unsigned long n, char *why, size_t len)
{
  static const unsigned long F[5] = { 3, 5, 17, 257, 65537 };
  int i;
  while (n % 2 == 0) n /= 2;
  for (i = 0; i < 5; i++)
    if (n % F[i] == 0) {
      n /= F[i];
      if (n % F[i] == 0) { snprintf(why, len, "%lu twice", F[i]); return 0; }
    }
  if (n > 1) { snprintf(why, len, "%lu is left, not a product of Fermat primes", n); return 0; }
  *why = 0;
  return 1;
}

static int check(void)
{
  char why[80];
  unsigned long n;
  /* the two tests agree for every n up to 10^5 */
  for (n = 3; n <= 100000; n++)
    if (gauss(n, why, sizeof why) != pow2(phi(n))) return 1;
  return !(!gauss(26, why, sizeof why) && phi(26) == 12 && !pow2(12) && !pow2(13 - 1) &&
           gauss(17, why, sizeof why) && gauss(24, why, sizeof why));
}

int main(int argc, char **argv)
{
  unsigned long n = 26, k;
  char why[80];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    n = strtoul(argv[1], NULL, 10);
    if (n < 3 || n > 1000000000UL) {
      fprintf(stderr, "usage: fact38 [-c] [N]   (N from 3 to 10^9)\n");
      return 2;
    }
  }
  if (n == 26) {
    printf("fact 38: a regular 26-gon cannot be drawn with compass and straightedge\n\n"
           "an n-gon can be drawn when n is a power of 2 times distinct Fermat primes\n"
           "(3, 5, 17, 257, 65537), which is when phi(n) is a power of 2:\n\n");
    for (k = 3; k <= 40; k++) {
      int ok = gauss(k, why, sizeof why);
      printf("  %2lu  phi %2lu  %s%s%s\n", k, phi(k), ok ? "yes" : "no ",
             ok ? "" : "   ", ok ? "" : why);
    }
    printf("\n26 = 2 x 13, and 13 = 2^2 x 3 + 1 is not 2^(2^k) + 1\n");
    return 0;
  }
  if (gauss(n, why, sizeof why)) printf("a regular %lu-gon can be drawn: phi(%lu) = %lu, a power of 2\n", n, n, phi(n));
  else printf("a regular %lu-gon cannot be drawn: %s; phi(%lu) = %lu\n", n, why, n, phi(n));
  return 0;
}
