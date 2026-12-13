/* fact37.c - fact 37 of doc/facts.txt, as text.
 *
 *   The 26th prime is 101.
 *
 * There are 25 primes below 100, and 101 is the first prime past 100,
 * so it is the 26th. Read the other way, pi(101) = 26: there are 26
 * primes up to 101.
 *
 *   ./fact37        show it: the primes up to 101 numbered, in rows of 10
 *   ./fact37 N      the Nth prime (1 to 10^7)
 *   ./fact37 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 10000000

/* the nth prime, by a sieve that grows until it holds n primes */
static unsigned nth(unsigned n)
{
  unsigned lim = 128;
  for (;;) {
    unsigned char *c = calloc(lim + 1, 1);
    unsigned i, j, k = 0;
    if (!c) return 0;
    for (i = 2; i <= lim; i++) {
      if (c[i]) continue;
      if (++k == n) { free(c); return i; }
      for (j = i; (unsigned long long)j * i <= lim; j++) c[j * i] = 1;
    }
    free(c);
    lim *= 2;
  }
}

static int check(void)
{
  unsigned n, d, k = 0;
  for (n = 2; n <= 101; n++) {   /* trial division this time */
    for (d = 2; d * d <= n && n % d; d++) ;
    if (d * d > n) k++;
  }
  return !(k == 26 && nth(26) == 101 && nth(25) == 97);
}

int main(int argc, char **argv)
{
  unsigned n = 26, p, i, k;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    n = (unsigned)atol(argv[1]);
    if (n < 1 || n > MAXN) {
      fprintf(stderr, "usage: fact37 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
  }
  p = nth(n);
  if (n == 26) printf("fact 37: the 26th prime is 101\n\n");
  else printf("prime number %u is %u\n\n", n, p);
  if (n <= 200) {
    for (i = 1, k = 2; i <= n; k++) {
      unsigned d;
      for (d = 2; d * d <= k && k % d; d++) ;
      if (d * d <= k) continue;
      if (i == n) printf("  [%u: %u]\n", i, k);
      else if (i % 6 == 0) printf("  %3u: %u\n", i, k);
      else printf("  %3u: %-4u", i, k);
      i++;
    }
  }
  if (n == 26)
    printf("\n25 primes are below 100, and 101 is the first one past it; it reads the\n"
           "same both ways, and so does 26 in base 5 (101)\n");
  return 0;
}
