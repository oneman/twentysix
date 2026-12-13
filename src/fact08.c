/* fact08.c - fact 8 of doc/facts.txt, as text.
 *
 *   26 is a nontotient and a noncototient: no n has phi(n) = 26 and no
 *   n has n - phi(n) = 26.
 *
 * phi(n) counts the numbers from 1 to n with no factor in common with n,
 * and n - phi(n), the cototient, the ones that do share one. 26 is the
 * second even nontotient after 14, and the second noncototient after 10.
 * A finite search settles it: phi(x) >= sqrt(x/2), so phi(x) = m needs
 * x <= 2m^2; and a composite x has a prime factor p <= sqrt(x), whose
 * x/p multiples all share it, so x - phi(x) >= sqrt(x) and m needs
 * x <= m^2 (a prime x gives x - phi(x) = 1).
 *
 *   ./fact08        show it: the search for 26, then the even
 *                   nontotients and the noncototients up to 100
 *   ./fact08 N      the same for N (1 to 2000), listing up to N if
 *                   that is more than 100
 *   ./fact08 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 2000

static unsigned *phi;    /* phi[x] for x <= 2 MAXN^2 */

static void sieve(unsigned top)
{
  unsigned x, p;
  phi = malloc((top + 1) * sizeof *phi);
  if (!phi) { fputs("fact08: out of memory\n", stderr); exit(1); }
  for (x = 0; x <= top; x++) phi[x] = x;
  for (p = 2; p <= top; p++)
    if (phi[p] == p)
      for (x = p; x <= top; x += p) phi[x] -= phi[x] / p;
}

static unsigned gcd(unsigned a, unsigned b) { while (b) { unsigned t = a % b; a = b; b = t; } return a; }

/* the x with phi(x) = m (tot) or x - phi(x) = m; prints them if asked */
static int solve(unsigned m, int tot, int print)
{
  unsigned x, top = tot ? 2 * m * m : m * m, k = 0;
  if (!tot && m == 1) top = 0;    /* every prime: say so instead */
  for (x = 1; x <= top; x++)
    if ((tot ? phi[x] : x - phi[x]) == m) {
      if (print) printf(k ? ", %u" : "%u", x);
      k++;
    }
  return (int)k;
}

/* the values up to upto that phi(x) or x - phi(x) never takes; every x
 * that could reach them is at most 2 upto^2 */
static void list(unsigned upto, int tot)
{
  unsigned m, x, col = 2;
  unsigned char *hit = calloc(upto + 1, 1);
  if (!hit) { fputs("fact08: out of memory\n", stderr); exit(1); }
  for (x = 1; x <= 2 * upto * upto; x++) {
    unsigned v = tot ? phi[x] : x - phi[x];
    if (v <= upto) hit[v] = 1;
  }
  printf("\n%s up to %u:\n\n ", tot ? "even nontotients" : "noncototients", upto);
  for (m = tot ? 2 : 1; m <= upto; m += tot ? 2 : 1)
    if (!hit[m]) {
      if (col > 66) { printf("\n "); col = 2; }
      col += printf(m == 26 ? " [%u]" : " %u", m);
    }
  printf("\n");
  free(hit);
}

static int check(void)
{
  unsigned x, k, c;
  int ok = 1;
  /* count phi by gcd, independently of the sieve, up to 2 x 26^2 */
  for (x = 1; x <= 2 * 26 * 26; x++) {
    for (k = 1, c = 0; k <= x; k++) c += gcd(k, x) == 1;
    if (c != phi[x]) ok = 0;
    if (c == 26 || (x <= 26 * 26 && x - c == 26)) ok = 0;
  }
  /* 14 is the only smaller even nontotient, 10 the only smaller noncototient */
  for (x = 2; x < 26; x += 2) if (!solve(x, 1, 0) != (x == 14)) ok = 0;
  for (x = 2; x < 26; x++) if (!solve(x, 0, 0) != (x == 10)) ok = 0;
  return !(ok && !solve(26, 1, 0) && !solve(26, 0, 0));
}

int main(int argc, char **argv)
{
  unsigned n = 26, upto, k;

  if (argc > 1 && !strcmp(argv[1], "-c")) { sieve(2 * 26 * 26); return check(); }
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact08 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  upto = n > 100 ? n : 100;
  sieve(2 * upto * upto);
  if (n == 26)
    printf("fact 8: 26 is a nontotient and a noncototient: no n has phi(n) = 26 and "
           "no n has n - phi(n) = 26\n\n");

  printf("phi(x) = %u: x can be at most 2 x %u^2 = %u since phi(x) >= sqrt(x/2)\n  ",
         n, n, 2 * n * n);
  k = solve(n, 1, 1);
  if (!k) printf("no such x: %u is a nontotient%s\n", n,
                 n % 2 && n > 1 ? " (phi(x) is even for every x > 2)" : "");
  else printf("\n  %u solution%s: %u is a totient\n", k, k == 1 ? "" : "s", n);

  printf("\nx - phi(x) = %u: ", n);
  if (n == 1) printf("every prime x\n");
  else {
    printf("a prime x gives 1, and a composite x has x - phi(x) >= sqrt(x),\n"
           "so x can be at most %u^2 = %u\n  ", n, n * n);
    k = solve(n, 0, 1);
    if (!k) printf("no such x: %u is a noncototient\n", n);
    else printf("\n  %u solution%s: %u is a cototient\n", k, k == 1 ? "" : "s", n);
  }

  list(upto, 1);
  printf("(every odd number above 1 is a nontotient too)\n");
  list(upto, 0);
  return 0;
}
