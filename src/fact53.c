/* fact53.c - fact 53 of doc/facts.txt, as text.
 *
 *   n x reverse(n) + 1 is prime for 24, 25 and 26: 24 x 42 + 1 = 1009,
 *   25 x 52 + 1 = 1301 and 26 x 62 + 1 = 1613. 24, 25, 26 is the first
 *   run of three numbers in a row that do this.
 *
 * reverse(n) is n with its digits the other way round. The next runs of
 * three start at 61, 80, 209 and 253; the first run of four starts at
 * 2458, and up to 10^6 no run is longer than four.
 *
 *   ./fact53        show it: n from 1 to 40, and the runs of three up to
 *                   10^4
 *   ./fact53 N      the runs of three up to N (to 10^6; that takes a
 *                   minute), and the longest
 *   ./fact53 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

static u64 rev(u64 n)
{
  u64 r = 0;
  for (; n; n /= 10) r = r * 10 + n % 10;
  return r;
}

static int isprime(u64 n)
{
  u64 p;
  if (n < 2) return 0;
  if (n % 2 == 0) return n == 2;
  for (p = 3; p * p <= n; p += 2) if (n % p == 0) return 0;
  return 1;
}

static int works(u64 n) { return isprime(n * rev(n) + 1); }

static int check(void)
{
  u64 n;
  for (n = 1; n < 24; n++) if (works(n) && works(n + 1) && works(n + 2)) return 1;
  return !(works(24) && works(25) && works(26) && 24 * 42 + 1 == 1009 && 25 * 52 + 1 == 1301 &&
           26 * 62 + 1 == 1613 && !works(23) && !works(27));
}

int main(int argc, char **argv)
{
  u64 lim = 10000, n;
  int run = 0, best = 0;
  u64 bestat = 0;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    lim = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || lim < 1 || lim > 1000000) {
      fprintf(stderr, "usage: fact53 [-c] [N]   (N from 1 to 10^6)\n");
      return 2;
    }
  } else {
    printf("fact 53: n x reverse(n) + 1 is prime for 24, 25 and 26, the first three\n"
           "numbers in a row that do this\n\n");
    for (n = 1; n <= 40; n++)
      printf("  %2llu x %2llu + 1 = %4llu  %s%s\n", n, rev(n), n * rev(n) + 1, works(n) ? "prime" : "",
             n >= 24 && n <= 26 ? "   <-" : "");
    printf("\n");
  }
  printf("runs of three or more up to %llu, by where they start:\n\n ", lim);
  for (n = 1; n <= lim + 1; n++) {
    if (n <= lim && works(n)) { run++; continue; }
    if (run >= 3) printf(" %llu%s", n - run, run > 3 ? "(4+)" : "");
    if (run > best) { best = run; bestat = n - run; }
    run = 0;
  }
  printf("\n\nthe longest run up to %llu is %d, from %llu\n", lim, best, bestat);
  return 0;
}
