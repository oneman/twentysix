/* fact48.c - fact 48 of doc/facts.txt, as text.
 *
 *   26 is 222 in base 3: the smallest number written as three equal
 *   prime digits in a prime base. The next is 62 = 222 in base 5, 26
 *   written backwards.
 *
 * Three digits d in base b make d x (b^2 + b + 1). A prime digit is at
 * least 2 and must be below the base, so the base is at least 3, and
 * 2 x (9 + 3 + 1) = 26 is the least; then 2 x 31 = 62, 3 x 31 = 93 and
 * 2 x 57 = 114.
 *
 *   ./fact48        show it: every such number up to 400, and 26 and 62
 *                   taken apart by place value
 *   ./fact48 N      every such number up to N (to 10^7)
 *   ./fact48 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char dig(int d) { return d < 10 ? '0' + d : 'A' + d - 10; }

static int isprime(long n)
{
  long p;
  if (n < 2) return 0;
  for (p = 2; p * p <= n; p++) if (n % p == 0) return 0;
  return 1;
}

/* the numbers ddd in base b up to lim, d and b prime, d < b, in order */
static int list(long lim, long *v, int *dd, int *bb, int max)
{
  long b, d;
  int k = 0, i, j;
  for (b = 3; b * b + b + 1 <= lim; b++) {
    if (!isprime(b)) continue;
    for (d = 2; d < b && d * (b * b + b + 1) <= lim; d++)
      if (isprime(d) && k < max) { v[k] = d * (b * b + b + 1); dd[k] = d; bb[k] = b; k++; }
  }
  for (i = 1; i < k; i++)        /* insertion sort by value */
    for (j = i; j > 0 && v[j] < v[j - 1]; j--) {
      long t = v[j]; int td = dd[j], tb = bb[j];
      v[j] = v[j - 1]; dd[j] = dd[j - 1]; bb[j] = bb[j - 1];
      v[j - 1] = t; dd[j - 1] = td; bb[j - 1] = tb;
    }
  return k;
}

static int check(void)
{
  long v[64], n;
  int d[64], b[64], k = list(1000, v, d, b, 64);
  /* plainly: no n below 26 has three equal prime digits in a prime base */
  for (n = 1; n < 26; n++) {
    long base;
    for (base = 3; base < n; base++)
      if (isprime(base) && n / (base * base) < base && n >= base * base) {
        long a = n / (base * base), m = n / base % base, c = n % base;
        if (a == m && m == c && isprime(a)) return 1;
      }
  }
  return !(k > 2 && v[0] == 26 && d[0] == 2 && b[0] == 3 && v[1] == 62 && b[1] == 5 &&
           2 * 9 + 2 * 3 + 2 == 26 && 2 * 25 + 2 * 5 + 2 == 62);
}

int main(int argc, char **argv)
{
  static long v[100000];
  static int d[100000], b[100000];
  long lim = 400;
  int k, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    lim = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || lim < 1 || lim > 10000000) {
      fprintf(stderr, "usage: fact48 [-c] [N]   (N from 1 to 10^7)\n");
      return 2;
    }
  }
  k = list(lim, v, d, b, 100000);
  if (argc == 1) {
    printf("fact 48: 26 is 222 in base 3, the smallest number written as three equal\n"
           "prime digits in a prime base; next is 62 = 222 in base 5\n\n");
    printf("  222 in base 3 = 2 x 9 + 2 x 3 + 2 x 1 = 18 + 6 + 2 = 26\n");
    printf("  222 in base 5 = 2 x 25 + 2 x 5 + 2 x 1 = 50 + 10 + 2 = 62\n\n");
    printf("a prime digit is at least 2 and below the base, so the base is at least 3:\n\n");
  }
  for (i = 0; i < k; i++)
    printf("  %7ld = %c%c%c in base %d   (%d x %d)\n", v[i], dig(d[i]), dig(d[i]), dig(d[i]), b[i], d[i],
           b[i] * b[i] + b[i] + 1);
  if (!k) printf("none up to %ld; the first is 26\n", lim);
  return 0;
}
