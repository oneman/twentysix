/* fact04.c - fact 4 of doc/facts.txt, as text.
 *
 *   26 is the only number between a square and a cube.
 *
 * 25 = 5^2 is just below it and 27 = 3^3 just above. Fermat claimed and
 * Euler proved that y^3 = x^2 + 2 has no positive solution but x = 5,
 * y = 3, so no other n has n - 1 a square and n + 1 a cube. The other
 * way round, x^2 = y^3 + 2 (n - 1 a cube, n + 1 a square), the search
 * finds nothing at all.
 *
 *   ./fact04        search n up to 10^7 for both kinds, and list the
 *                   near misses: cubes at most 10 from a neighbouring square
 *   ./fact04 N      the same search up to N (up to 10^18)
 *   ./fact04 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXLIM 1000000000000000000ULL
#define NEAR 10

/* the integer square root and cube root, rounded down */
static u64 isqrt(u64 v)
{
  u64 r = 0, b = 1ULL << 31;
  for (; b; b >>= 1)
    if ((r + b) * (r + b) <= v) r += b;
  return r;
}

static u64 icbrt(u64 v)
{
  u64 r = 0, b = 1ULL << 20;
  for (; b; b >>= 1)
    if ((r + b) * (r + b) * (r + b) <= v) r += b;
  return r;
}

static int square(u64 v) { u64 r = isqrt(v); return r * r == v; }

/* walk the cubes y^3 <= lim + 1; report n = y^3 - 1 with n - 1 square,
 * and n = y^3 + 1 with n + 1 square */
static int search(u64 lim, int print)
{
  u64 y, found = 0;
  for (y = 1; y * y * y <= lim + 1; y++) {
    u64 c = y * y * y;
    if (c >= 3 && square(c - 2)) {
      found++;
      if (print)
        printf("  n = %llu:  %llu = %llu^2 below, %llu = %llu^3 above\n",
               c - 1, c - 2, isqrt(c - 2), c, y);
    }
    if (c + 1 <= lim && square(c + 2)) {
      found++;
      if (print)
        printf("  n = %llu:  %llu = %llu^3 below, %llu = %llu^2 above\n",
               c + 1, c, y, c + 2, isqrt(c + 2));
    }
  }
  return (int)found;
}

static void near(u64 lim)
{
  u64 y;
  printf("\nnear misses: each cube next to the square just below or just above it,\n"
         "when the two are at most %d apart (up to %llu)\n\n", NEAR, lim);
  printf("        cube      square   cube - square\n");
  for (y = 1; y * y * y <= lim; y++) {
    u64 c = y * y * y, x = isqrt(c), s[2];
    int i;
    s[0] = x * x == c ? x - 1 : x;    /* the square below, or 0 */
    s[1] = x + 1;                     /* the square above */
    for (i = 0; i < 2; i++) {
      long long d = (long long)c - (long long)(s[i] * s[i]);
      if (!s[i] || s[i] * s[i] > lim || d < -NEAR || d > NEAR) continue;
      printf("  %10llu  %10llu   %+5lld   %llu^3 and %llu^2%s\n", c, s[i] * s[i], d, y, s[i],
             d == 2 ? "   <- 26 between them" : d == -2 ? "   <- a number between them" : "");
    }
  }
  printf("\n(a sixth power such as 64 = 4^3 = 8^2 is a cube and a square at once)\n");
}

static int check(void)
{
  /* walk the squares this time, not the cubes */
  u64 x, lim = 10000000, hits = 0, at = 0;
  for (x = 1; x * x + 2 <= lim + 1; x++) {
    u64 n = x * x + 1, c = icbrt(n + 1);
    if (c * c * c == n + 1) { hits++; at = n; }
  }
  return !(hits == 1 && at == 26 && search(lim, 0) == 1 &&
           square(25) && icbrt(27) == 3 && !square(24));
}

int main(int argc, char **argv)
{
  u64 lim = 10000000;
  int k;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long long v = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || argv[1][0] == '-' || v < 1 || v > MAXLIM) {
      fprintf(stderr, "usage: fact04 [-c] [N]   (search up to N, 1 to 10^18)\n");
      return 2;
    }
    lim = v;
  }
  if (lim >= 26)
    printf("fact 4: 26 is the only number between a square and a cube\n\n");
  printf("numbers n up to %llu with a square on one side and a cube on the other:\n\n", lim);
  k = search(lim, 1);
  if (!k) printf("  none\n");
  printf("\n%d found (%llu cubes checked)\n", k, icbrt(lim + 1));
  printf("Euler proved y^3 = x^2 + 2 has only x = 5, y = 3 in positive whole numbers,\n"
         "so 26 is the only one however far the search goes\n");
  near(lim);
  return 0;
}
