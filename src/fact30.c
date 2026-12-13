/* fact30.c - fact 30 of doc/facts.txt, as text.
 *
 *   26 = 3^3 - 1^3, a difference of two cubes.
 *
 * Take a 3 x 3 x 3 block of 27 small cubes and pull out one corner
 * cube: 26 are left. a^3 - b^3 = (a - b)(a^2 + ab + b^2), so for each
 * divisor d = a - b of N there is at most one b, and a search over
 * a - b up to the cube root of N finds every way.
 *
 *   ./fact30        show it: 26 as 27 - 1, the block layer by layer,
 *                   and the differences of two cubes up to 100
 *   ./fact30 N      every way to write N (1 to 10^12) as a^3 - b^3
 *   ./fact30 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 1000000000000ULL

static u64 isqrt(u64 v)
{
  u64 r = 0, bit = 1ULL << 62;
  while (bit > v) bit >>= 2;
  while (bit) {
    if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; }
    else r >>= 1;
    bit >>= 2;
  }
  return r;
}

/* every a > b >= 1 with a^3 - b^3 = n; returns how many, fills as/bs.
 * With d = a - b, n = 3 d b^2 + 3 d^2 b + d^3, a quadratic in b. */
static int ways(u64 n, u64 *as, u64 *bs, int max)
{
  u64 d, b;
  int k = 0;
  for (d = 1; d * d * d < n; d++) {
    u64 disc, r;
    if (n % d) continue;
    disc = 12 * d * n - 3 * d * d * d * d;
    r = isqrt(disc);
    if (r * r != disc || r <= 3 * d * d || (r - 3 * d * d) % (6 * d)) continue;
    b = (r - 3 * d * d) / (6 * d);
    if (b >= 1 && 3 * d * b * b + 3 * d * d * b + d * d * d == n && k < max) {
      as[k] = b + d; bs[k] = b; k++;
    }
  }
  return k;
}

/* the slow and plain way, for the check */
static int plain(u64 n)
{
  u64 a, b;
  int k = 0;
  for (a = 1; a * a * a - (a - 1) * (a - 1) * (a - 1) <= n; a++)
    for (b = 1; b < a; b++)
      if (a * a * a - b * b * b == n) k++;
  return k;
}

static int check(void)
{
  u64 as[8], bs[8];
  return !(27 - 1 == 26 && ways(26, as, bs, 8) == 1 && as[0] == 3 && bs[0] == 1 &&
           plain(26) == 1);
}

int main(int argc, char **argv)
{
  u64 n = 26, as[64], bs[64], v;
  int k, i, r, c, l;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    n = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 1 || n > MAXN) {
      fprintf(stderr, "usage: fact30 [-c] [N]   (N from 1 to 10^12)\n");
      return 2;
    }
  }
  k = ways(n, as, bs, 64);
  if (n == 26) printf("fact 30: 26 = 3^3 - 1^3, a difference of two cubes\n\n");
  if (!k) printf("%llu is not a difference of two positive cubes\n", n);
  for (i = 0; i < k; i++)
    printf("  %llu = %llu^3 - %llu^3 = %llu - %llu\n", n, as[i], bs[i],
           as[i] * as[i] * as[i], bs[i] * bs[i] * bs[i]);

  if (k && as[0] <= 6) {
    /* the block layer by layer, the corner cube taken out as . */
    u64 a = as[0], b = bs[0];
    printf("\nthe %llu x %llu x %llu block, top layer first, the %llu x %llu x %llu "
           "corner taken out:\n\n", a, a, a, b, b, b);
    for (r = 0; r < (int)a; r++) {
      printf("  ");
      for (l = 0; l < (int)a; l++) {
        if (l) printf("   ");
        for (c = 0; c < (int)a; c++)
          putchar(l < (int)b && r < (int)b && c < (int)b ? '.' : '#');
      }
      putchar('\n');
    }
    printf("\n  %llu cubes left\n", a * a * a - b * b * b);
  }

  if (n == 26) {
    printf("\nthe differences of two positive cubes up to 100:\n\n ");
    for (v = 1; v <= 100; v++)
      if (ways(v, as, bs, 64)) printf(v == 26 ? " [26]" : " %llu", v);
    printf("\n\nand 26 is the only one between a square and a cube (fact 4)\n");
  }
  return 0;
}
