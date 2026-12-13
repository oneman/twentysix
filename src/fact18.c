/* fact18.c - fact 18 of doc/facts.txt, as text.
 *
 *   There are 26 sporadic simple groups.
 *
 * The finite simple groups are the cyclic groups of prime order, the
 * alternating groups, the groups of Lie type (all infinite families),
 * and 26 more that fit no family: the sporadic groups. (The Tits group
 * 2F4(2)' is sometimes counted as a 27th; here it is not.) 20 of them,
 * the happy family, live inside the largest, the Monster, in three
 * generations: the 5 Mathieu groups, 7 more from the Leech lattice, and
 * 8 more in the Monster; the other 6 are the pariahs.
 *
 * Source: https://en.wikipedia.org/wiki/26_(number) for the count, and
 * https://en.wikipedia.org/wiki/Sporadic_group for the list, the orders
 * as products of primes and their decimal values. The orders are kept as
 * prime factorizations and multiplied out here with a small bignum.
 *
 *   ./fact18        show it: the 26 by generation, each order as primes
 *                   and in full
 *   ./fact18 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#define NP 18          /* the primes that divide some order: 2 .. 71 */
#define LIMBS 8        /* base 10^9, so up to 72 digits */

static const unsigned prime[NP] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31,
                                    37, 41, 43, 47, 59, 67, 71 };

struct group {
  const char *sym, *name;
  int gen;                    /* 1, 2, 3 = happy family, 0 = pariah */
  unsigned char e[NP];        /* exponent of each prime above */
};

/*                                          2  3  5  7 11 13 17 19 23 29 31 37 41 43 47 59 67 71 */
static const struct group G[] = {
  { "M11",  "Mathieu group M11",       1, { 4, 2, 1, 0, 1 } },
  { "M12",  "Mathieu group M12",       1, { 6, 3, 1, 0, 1 } },
  { "M22",  "Mathieu group M22",       1, { 7, 2, 1, 1, 1 } },
  { "M23",  "Mathieu group M23",       1, { 7, 2, 1, 1, 1, 0, 0, 0, 1 } },
  { "M24",  "Mathieu group M24",       1, {10, 3, 1, 1, 1, 0, 0, 0, 1 } },
  { "J2",   "Janko group J2",          2, { 7, 3, 2, 1 } },
  { "HS",   "Higman-Sims group",       2, { 9, 2, 3, 1, 1 } },
  { "McL",  "McLaughlin group",        2, { 7, 6, 3, 1, 1 } },
  { "Suz",  "Suzuki group",            2, {13, 7, 2, 1, 1, 1 } },
  { "Co3",  "Conway group Co3",        2, {10, 7, 3, 1, 1, 0, 0, 0, 1 } },
  { "Co2",  "Conway group Co2",        2, {18, 6, 3, 1, 1, 0, 0, 0, 1 } },
  { "Co1",  "Conway group Co1",        2, {21, 9, 4, 2, 1, 1, 0, 0, 1 } },
  { "He",   "Held group",              3, {10, 3, 2, 3, 0, 0, 1 } },
  { "Fi22", "Fischer group Fi22",      3, {17, 9, 2, 1, 1, 1 } },
  { "HN",   "Harada-Norton group",     3, {14, 6, 6, 1, 1, 0, 0, 1 } },
  { "Th",   "Thompson group",          3, {15,10, 3, 2, 0, 1, 0, 1, 0, 0, 1 } },
  { "Fi23", "Fischer group Fi23",      3, {18,13, 2, 1, 1, 1, 1, 0, 1 } },
  { "Fi24'","Fischer group Fi24'",     3, {21,16, 2, 3, 1, 1, 1, 0, 1, 1 } },
  { "B",    "Baby Monster",            3, {41,13, 6, 2, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1 } },
  { "M",    "Monster",                 3, {46,20, 9, 6, 2, 3, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 0, 1 } },
  { "J1",   "Janko group J1",          0, { 3, 1, 1, 1, 1, 0, 0, 1 } },
  { "J3",   "Janko group J3",          0, { 7, 5, 1, 0, 0, 0, 1, 1 } },
  { "Ru",   "Rudvalis group",          0, {14, 3, 3, 1, 0, 1, 0, 0, 0, 1 } },
  { "O'N",  "O'Nan group",             0, { 9, 4, 1, 3, 1, 0, 0, 1, 0, 0, 1 } },
  { "Ly",   "Lyons group",             0, { 8, 7, 6, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1 } },
  { "J4",   "Janko group J4",          0, {21, 3, 1, 1, 3, 0, 0, 0, 1, 1, 1, 1, 0, 1 } },
};
#define NG (int)(sizeof G / sizeof G[0])

static const char *GEN[4] = {
  "the pariahs: 6 not inside the Monster",
  "first generation: the 5 Mathieu groups",
  "second generation: 7 from the Leech lattice",
  "third generation: 8 more inside the Monster",
};

/* little-endian base 10^9 */
typedef struct { unsigned v[LIMBS]; int n; } big;

static void mul(big *b, unsigned m)
{
  unsigned long long c = 0;
  int i;
  for (i = 0; i < b->n; i++) {
    c += (unsigned long long)b->v[i] * m;
    b->v[i] = c % 1000000000u;
    c /= 1000000000u;
  }
  if (c && b->n < LIMBS) b->v[b->n++] = (unsigned)c;
}

static void order(const struct group *g, big *b)
{
  int i, k;
  b->v[0] = 1; b->n = 1;
  for (i = 0; i < NP; i++)
    for (k = 0; k < g->e[i]; k++) mul(b, prime[i]);
}

static int digits(const big *b, char *s)
{
  int i, len = sprintf(s, "%u", b->v[b->n - 1]);
  for (i = b->n - 2; i >= 0; i--) len += sprintf(s + len, "%09u", b->v[i]);
  return len;
}

static void factors(const struct group *g, char *s)
{
  int i, len = 0;
  for (i = 0; i < NP; i++) {
    if (!g->e[i]) continue;
    len += sprintf(s + len, len ? " x %u" : "%u", prime[i]);
    if (g->e[i] > 1) len += sprintf(s + len, "^%d", g->e[i]);
  }
}

/* log10 of the order, from the exponents alone */
static double log10order(const struct group *g)
{
  double s = 0;
  int i;
  for (i = 0; i < NP; i++) s += g->e[i] * log10((double)prime[i]);
  return s;
}

static int find(const char *sym)
{
  int i;
  for (i = 0; i < NG; i++) if (!strcmp(G[i].sym, sym)) return i;
  return -1;
}

static int check(void)
{
  /* decimal orders as the source prints them, commas dropped */
  static const struct { const char *sym, *dec; } spot[] = {
    { "M11", "7920" }, { "M24", "244823040" }, { "J1", "175560" }, { "Ly", "51765179004000000" },
    { "Co1", "4157776806543360000" }, { "J4", "86775571046077562880" },
    { "B", "4154781481226426191177580544000000" },
    { "M", "808017424794512875886459904961710757005754368000000000" },
  };
  int i, cnt[4] = { 0 }, ok = NG == 26;
  char s[100];
  for (i = 0; i < NG; i++) cnt[G[i].gen]++;
  ok &= cnt[1] == 5 && cnt[2] == 7 && cnt[3] == 8 && cnt[0] == 6;
  ok &= cnt[1] + cnt[2] + cnt[3] == 20;
  for (i = 0; i < (int)(sizeof spot / sizeof spot[0]); i++) {
    int k = find(spot[i].sym);
    big b;
    if (k < 0) return 1;
    order(&G[k], &b);
    digits(&b, s);
    ok &= !strcmp(s, spot[i].dec);
  }
  /* a second way: the digit count of each order from its logarithm */
  for (i = 0; i < NG; i++) {
    big b;
    order(&G[i], &b);
    ok &= digits(&b, s) == (int)log10order(&G[i]) + 1;
  }
  return !ok;
}

int main(int argc, char **argv)
{
  int gen, i, k = 0;
  char f[200], d[100];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    fputs("usage: fact18 [-c]\n", stderr);
    return 2;
  }

  printf("fact 18: there are 26 sporadic simple groups\n\n");
  printf("every finite simple group is cyclic of prime order, alternating, of Lie\n"
         "type, or one of 26 sporadic groups that belong to no infinite family\n"
         "(the Tits group is sometimes counted as a 27th; it is not counted here)\n\n");
  for (gen = 1; gen <= 4; gen++) {
    int g = gen % 4;
    printf("%s\n", GEN[g]);
    for (i = 0; i < NG; i++) {
      big b;
      int len;
      if (G[i].gen != g) continue;
      order(&G[i], &b);
      factors(&G[i], f);
      len = digits(&b, d);
      printf("%4d  %-6s %-21s %s\n", ++k, G[i].sym, G[i].name, f);
      printf("%34s= %s  (%d digit%s)\n", "", d, len, len > 1 ? "s" : "");
    }
    putchar('\n');
  }
  printf("5 + 7 + 8 = 20 in the happy family, + 6 pariahs = %d sporadic groups\n", k);
  printf("the smallest is M11 (order 7920), the largest the Monster, %d digits long\n",
         (int)log10order(&G[find("M")]) + 1);
  printf("\nsource: en.wikipedia.org/wiki/26_(number) and wiki/Sporadic_group\n");
  return 0;
}
