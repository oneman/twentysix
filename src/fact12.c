/* fact12.c - fact 12 of doc/facts.txt, as text.
 *
 *   0^2 + 1^2 + ... + 24^2 = 4900 = 70^2, so in 26 dimensions the vector
 *   rho = (0, 1, 2, ..., 24 | 70) has norm 0.
 *
 * Lucas's cannonball problem: a square pyramid of cannonballs, 1 on top,
 * then 2 x 2, ..., n x n at the bottom, can be laid out again as one
 * square only for n = 1 and n = 24 (4900 balls, 70 x 70). So under the
 * product x.x = x1^2 + ... + x25^2 - x26^2 of 26 dimensions (25 of space
 * and 1 of time) rho has norm 0. It is the Weyl vector of II(25,1), the
 * even self-dual Lorentzian lattice in 26 dimensions, and the Leech
 * lattice can be built from the vectors r of norm 2 with r.rho = -1
 * (source: https://arxiv.org/abs/math/9808136).
 *
 *   ./fact12        show it: search n up to 1,000,000 for sums of the
 *                   first n squares that are squares, then rho and its norm
 *   ./fact12 N      search n up to N instead (1 to 2,000,000)
 *   ./fact12 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 2000000ul            /* the sum stays below 2^64 */

static uint64_t pyramid(uint64_t n) { return n * (n + 1) / 2 * (2 * n + 1) / 3; }

/* the integer square root */
static uint64_t isqrt(uint64_t v)
{
  uint64_t r = (uint64_t)sqrt((double)v);
  while (r * r > v) r--;
  while ((r + 1) * (r + 1) <= v) r++;
  return r;
}

/* x.x = x1^2 + ... + x25^2 - x26^2 */
static int64_t norm(const int64_t *x)
{
  int64_t s = 0;
  int i;
  for (i = 0; i < 25; i++) s += x[i] * x[i];
  return s - x[25] * x[25];
}

static int check(void)
{
  int64_t rho[26];
  uint64_t n, sum = 0, found = 0;
  int i;
  /* add the squares one by one, independently of pyramid() */
  for (n = 1; n <= 1000000; n++) {
    sum += n * n;
    if (sum != pyramid(n)) return 1;
    if (isqrt(sum) * isqrt(sum) == sum) {
      if (n != 1 && n != 24) return 1;
      found++;
    }
  }
  for (i = 0; i < 25; i++) rho[i] = i;
  rho[25] = 70;
  return !(found == 2 && pyramid(24) == 4900 && 70 * 70 == 4900 && norm(rho) == 0);
}

int main(int argc, char **argv)
{
  uint64_t limit = 1000000, n, s, r, found = 0;
  int64_t rho[26];
  int i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long v = strtoul(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > MAXN) {
      fprintf(stderr, "usage: fact12 [-c] [N]   (N from 1 to %lu)\n", MAXN);
      return 2;
    }
    limit = v;
  }

  printf("fact 12: 0^2 + 1^2 + ... + 24^2 = 4900 = 70^2, so in 26 dimensions\n"
         "rho = (0, 1, 2, ..., 24 | 70) has norm 0\n\n");
  printf("a square pyramid of n layers, 1 x 1 on top down to n x n, has\n"
         "1^2 + 2^2 + ... + n^2 = n(n+1)(2n+1)/6 balls; when is that a square?\n\n");
  printf("   n    balls   nearest square\n");
  for (n = 1; n <= 30 && n <= limit; n++) {
    s = pyramid(n);
    r = isqrt(s);
    if (s - r * r > (r + 1) * (r + 1) - s) r++;
    printf("%4lu %8lu   %lu^2 = %lu%s\n", (unsigned long)n, (unsigned long)s, (unsigned long)r,
           (unsigned long)(r * r), r * r == s ? "   a square" : "");
  }
  if (limit > 30) printf("  ...\n");

  printf("\nsearching n = 1 .. %lu:\n\n", (unsigned long)limit);
  for (n = 1; n <= limit; n++) {
    s = pyramid(n);
    r = isqrt(s);
    if (r * r == s) {
      found++;
      printf("  n = %lu: %lu = %lu^2%s\n", (unsigned long)n, (unsigned long)s,
             (unsigned long)r, n == 24 ? "   <- 24 layers, 70 x 70" : "");
    }
  }
  printf("\n%lu found%s\n", (unsigned long)found,
         limit >= 24 ? ": n = 24 is the only one after 1 (Lucas's cannonball problem)" : "");

  for (i = 0; i < 25; i++) rho[i] = i;
  rho[25] = 70;
  printf("\nin 26 dimensions, 25 of space and 1 of time, with\n"
         "x.x = x1^2 + ... + x25^2 - x26^2:\n\n  rho = (");
  for (i = 0; i < 25; i++) printf("%d%s", (int)rho[i], i == 12 ? ",\n          " : i < 24 ? ", " : "");
  printf(" | 70)\n\n  rho.rho = 0^2 + 1^2 + ... + 24^2 - 70^2 = %lu - %d = %d\n",
         (unsigned long)pyramid(24), 70 * 70, (int)norm(rho));
  printf("\nrho has norm 0. It is the Weyl vector of II(25,1), the even self-dual\n"
         "Lorentzian lattice in 26 dimensions, and the Leech lattice can be built\n"
         "from the vectors r of norm 2 with r.rho = -1\n"
         "(source: https://arxiv.org/abs/math/9808136)\n");
  return 0;
}
