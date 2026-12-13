/* fact52.c - fact 52 of doc/facts.txt, as text.
 *
 *   The divisors of 26 multiply to 1 x 2 x 13 x 26 = 676, a palindrome.
 *   26 is the smallest number that is neither a palindrome nor a prime
 *   and does this; 49 is next, and then 2285.
 *
 * The divisors of n pair off as d and n / d, so they multiply to n to
 * the power (number of divisors) / 2: 26^2 = 676, 49^(3/2) = 343 and
 * 2285^2 = 5221225. A prime's divisors multiply to the prime itself and
 * a palindrome n often gives a palindrome, so those are left out.
 *
 *   ./fact52        show it: the divisors and their product for 2 to 60,
 *                   and every such number up to 10^4
 *   ./fact52 N      every such number up to N (to 10^5)
 *   ./fact52 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXD 2000    /* decimal digits of a product */

/* a number as decimal digits, least significant first */
typedef struct { int n; unsigned char d[MAXD]; } big;

static void mul(big *a, long m)
{
  long carry = 0;
  int i;
  for (i = 0; i < a->n || carry; i++) {
    long v = (i < a->n ? a->d[i] : 0) * m + carry;
    if (i >= MAXD) { fprintf(stderr, "fact52: product too long\n"); exit(1); }
    a->d[i] = v % 10;
    carry = v / 10;
  }
  if (i > a->n) a->n = i;
}

static int bigpal(const big *a)
{
  int i;
  for (i = 0; i < a->n / 2; i++) if (a->d[i] != a->d[a->n - 1 - i]) return 0;
  return 1;
}

static void divprod(long n, big *a)
{
  long d;
  a->n = 1; a->d[0] = 1;
  for (d = 1; d <= n; d++) if (n % d == 0) mul(a, d);
}

static int pal(long n)
{
  char s[24];
  int i, k = snprintf(s, sizeof s, "%ld", n);
  for (i = 0; i < k / 2; i++) if (s[i] != s[k - 1 - i]) return 0;
  return 1;
}

static int isprime(long n)
{
  long p;
  if (n < 2) return 0;
  for (p = 2; p * p <= n; p++) if (n % p == 0) return 0;
  return 1;
}

static void print(const big *a)
{
  int i;
  for (i = a->n - 1; i >= 0; i--) putchar('0' + a->d[i]);
}

static int search(long lim, long *hit, int max)
{
  static big a;
  long n;
  int k = 0;
  for (n = 2; n <= lim; n++) {
    if (pal(n) || isprime(n)) continue;
    divprod(n, &a);
    if (bigpal(&a) && k < max) hit[k++] = n;
  }
  return k;
}

static int check(void)
{
  long hit[8];
  int k = search(10000, hit, 8);
  return !(k == 3 && hit[0] == 26 && hit[1] == 49 && hit[2] == 2285 && 1 * 2 * 13 * 26 == 676);
}

int main(int argc, char **argv)
{
  static big a;
  long lim = 10000, n, d, hit[64];
  int k, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    lim = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || lim < 2 || lim > 100000) {
      fprintf(stderr, "usage: fact52 [-c] [N]   (N from 2 to 10^5)\n");
      return 2;
    }
  } else {
    printf("fact 52: the divisors of 26 multiply to 1 x 2 x 13 x 26 = 676, a palindrome;\n"
           "26 is the smallest number, not a palindrome nor a prime, that does this\n\n");
    for (n = 2; n <= 60; n++) {
      int p = isprime(n), q = pal(n);
      divprod(n, &a);
      printf("  %2ld:", n);
      for (d = 1; d <= n; d++) if (n % d == 0) printf(" %ld", d);
      printf("  ->  ");
      print(&a);
      printf("%s\n", p ? "   (prime)" : q ? "   (palindrome)" : bigpal(&a) ? "   <- a palindrome" : "");
    }
    printf("\n");
  }
  k = search(lim, hit, 64);
  printf("numbers up to %ld, neither palindromes nor primes, whose divisors multiply to a\n"
         "palindrome:\n\n", lim);
  for (i = 0; i < k; i++) {
    divprod(hit[i], &a);
    printf("  %ld  ->  ", hit[i]);
    print(&a);
    printf("\n");
  }
  return 0;
}
