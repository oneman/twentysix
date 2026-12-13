/* fact03.c - fact 3 of doc/facts.txt, as text.
 *
 *   26 is the 10th semiprime.
 *
 * A semiprime is a product of two primes, which may be the same prime:
 * 4 6 9 10 14 15 21 22 25 26, and 26 = 2 x 13 is the 10th.
 *
 *   ./fact03        show it: the semiprimes up to 26 with their two
 *                   primes, and the same ten as a multiplication table
 *                   of primes, p x q with p <= q
 *   ./fact03 N      the same for the Nth semiprime
 *   ./fact03 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 10000

/* the smallest prime factor of n > 1 */
static unsigned least(unsigned n)
{
  unsigned d;
  if (n % 2 == 0) return 2;
  for (d = 3; d * d <= n; d += 2)
    if (n % d == 0) return d;
  return n;
}

static int isprime(unsigned n) { return n > 1 && least(n) == n; }

static int semiprime(unsigned n)
{
  unsigned p;
  if (n < 4) return 0;
  p = least(n);
  return p < n && isprime(n / p);
}

/* the nth semiprime, counting from 1 */
static unsigned nth(unsigned n)
{
  unsigned v, k = 0;
  for (v = 4;; v++)
    if (semiprime(v) && ++k == n) return v;
}

static const char *th(unsigned n)
{
  if (n % 100 / 10 == 1) return "th";
  return n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th";
}

static int check(void)
{
  /* multiply out every pair of primes p <= q below 26 and count the
   * products up to 26, independently of semiprime() */
  static const unsigned pr[] = { 2, 3, 5, 7, 11, 13, 17, 19, 23 };
  unsigned i, j, count = 0, found26 = 0;
  for (i = 0; i < 9; i++)
    for (j = i; j < 9; j++) {
      unsigned v = pr[i] * pr[j];
      if (v <= 26) count++;
      if (v == 26) found26++;
    }
  return !(count == 10 && found26 == 1 && nth(10) == 26 && semiprime(26) &&
           !semiprime(23) && !semiprime(24));
}

int main(int argc, char **argv)
{
  unsigned n = 10, top, v, k, p, q, w;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long a = strtoul(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact03 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  top = nth(n);

  if (n == 10) printf("fact 3: 26 is the 10th semiprime\n\n");
  else printf("the %u%s semiprime is %u\n\n", n, th(n), top);
  printf("a semiprime is a product of two primes (the same prime twice counts)\n\n");

  printf("semiprime    value   primes\n");
  for (v = 4, k = 0; v <= top; v++) {
    if (!semiprime(v)) continue;
    k++;
    if (n > 40 && k > 10 && k + 10 <= n) {
      if (k == 11) printf("  ...\n");
      continue;
    }
    p = least(v);
    printf("%9u %8u   %u x %u%s\n", k, v, p, v / p, k == n ? "   <-" : "");
  }

  /* the table of p x q, p <= q, up to the semiprime */
  if (top <= 200) {
    unsigned cols[64], nc = 0;
    for (q = 2; 2 * q <= top && nc < 64; q++)
      if (isprime(q)) cols[nc++] = q;
    w = top >= 100 ? 4 : 3;
    printf("\nthe same %u as a table of primes, p x q with p <= q, up to %u:\n\n%*s",
           n, top, (int)w + 2, "x");
    for (k = 0; k < nc; k++) printf(" %*u", (int)w, cols[k]);
    putchar('\n');
    for (p = 2; p * p <= top; p++) {
      char line[400];
      int len;
      if (!isprime(p)) continue;
      len = snprintf(line, sizeof line, "%*u", (int)w + 2, p);
      for (k = 0; k < nc; k++) {
        v = p * cols[k];
        if (cols[k] < p || v > top)
          len += snprintf(line + len, sizeof line - len, " %*s", (int)w, "");
        else
          len += snprintf(line + len, sizeof line - len, " %*u", (int)w, v);
      }
      while (len && line[len - 1] == ' ') line[--len] = 0;
      puts(line);
    }
    printf("\n%u = %u x %u is the last of the %u\n", top, least(top), top / least(top), n);
  }
  return 0;
}
