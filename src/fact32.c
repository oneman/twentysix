/* fact32.c - fact 32 of doc/facts.txt, as text.
 *
 *   10^2 + 24^2 = 26^2: the only right triangle with whole sides and
 *   hypotenuse 26.
 *
 * It is the 5-12-13 triangle doubled. A hypotenuse c has a primitive
 * triangle for each way of writing c as m^2 + n^2 with m > n > 0 coprime
 * and of opposite parity, and a scaled one for each such way for a
 * divisor of c. 26 = 1^2 + 5^2 but 1 and 5 are both odd, so no
 * primitive triangle; 13 = 2^2 + 3^2 gives 5-12-13, doubled 10-24-26.
 *
 *   ./fact32        show it: the search over every leg a, the triangle
 *                   and the squares on its sides
 *   ./fact32 N      every right triangle with whole sides and
 *                   hypotenuse N (1 to 10^7)
 *   ./fact32 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

/* the plain way, for the check */
static u64 isq(u64 v) { u64 r = 0; while ((r + 1) * (r + 1) <= v) r++; return r; }
static u64 gcd(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }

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

/* legs a < b with a^2 + b^2 = c^2 */
static int triangles(u64 c, u64 *as, u64 *bs, int max)
{
  u64 a;
  int k = 0;
  for (a = 1; 2 * a * a < c * c; a++) {
    u64 b2 = c * c - a * a, b = isqrt(b2);
    if (b * b == b2 && k < max) { as[k] = a; bs[k] = b; k++; }
  }
  return k;
}

static int check(void)
{
  u64 as[8], bs[8], a, b;
  int k = triangles(26, as, bs, 8), n = 0;
  for (a = 1; a < 26; a++)        /* plainly, every pair */
    for (b = a; b < 26; b++) n += a * a + b * b == 676;
  return !(k == 1 && n == 1 && as[0] == 10 && bs[0] == 24 && 100 + 576 == 676 &&
           isq(676) == 26);
}

int main(int argc, char **argv)
{
  u64 c = 26, as[256], bs[256], a;
  int k, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    c = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || c < 1 || c > 10000000) {
      fprintf(stderr, "usage: fact32 [-c] [N]   (N from 1 to 10^7)\n");
      return 2;
    }
  }
  k = triangles(c, as, bs, 256);
  if (c == 26) {
    printf("fact 32: 10^2 + 24^2 = 26^2, the only right triangle with whole sides "
           "and hypotenuse 26\n\n");
    printf("every leg a from 1 to 18 (past 26 / sqrt 2 the legs swap), and what is "
           "left for the other:\n\n");
    for (a = 1; 2 * a * a < 676; a++) {
      u64 r = 676 - a * a, b = isqrt(r);
      printf("  %2llu^2 = %3llu   676 - %3llu = %3llu %s\n", a, a * a, a * a, r,
             b * b == r ? "= 24^2   <-" : "not a square");
    }
    printf("\n");
  }
  if (!k) printf("no right triangle with whole sides has hypotenuse %llu\n", c);
  for (i = 0; i < k; i++) {
    u64 g = gcd(gcd(as[i], bs[i]), c);
    printf("  %llu^2 + %llu^2 = %llu^2   (%llu + %llu = %llu)", as[i], bs[i], c,
           as[i] * as[i], bs[i] * bs[i], c * c);
    if (g > 1) printf("   %llu x the %llu-%llu-%llu triangle", g, as[i] / g, bs[i] / g, c / g);
    else printf("   primitive");
    putchar('\n');
  }
  if (c == 26)
    printf("\n26 = 2 x 13, and 13 = 2^2 + 3^2 gives 5-12-13 (3^2 - 2^2, 2 x 3 x 2,\n"
           "3^2 + 2^2); 26 = 1^2 + 5^2 gives no triangle of its own, as 1 and 5 are\n"
           "both odd\n");
  return 0;
}
