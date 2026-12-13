/* fact39.c - fact 39 of doc/facts.txt, as text.
 *
 *   There are exactly two groups of order 26: the cyclic group Z26 and
 *   the dihedral group D13, the symmetries of a regular 13-gon.
 *
 * Any group of order 26 = 2 x 13 has an element a of order 13 (Cauchy)
 * and the subgroup it makes is normal (it has index 2), and an element b
 * of order 2. Then b a b = a^k for some k, and b^2 = 1 makes k^2 = 1
 * (mod 13). Only k = 1 and k = 12 = -1 do that, since 13 is prime: k = 1
 * gives ab = ba, the cyclic group, and k = -1 gives b a b = a^-1, the
 * dihedral group. They differ: Z26 has an element of order 26 and D13
 * has 13 elements of order 2.
 *
 *   ./fact39        show it: the k that work, and each group's element
 *                   orders, worked out from its multiplication table
 *   ./fact39 P      the same for order 2P, P an odd prime up to 1000
 *   ./fact39 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXP 1000

/* element (x, s) is a^x b^s; product in the group with b a b = a^k */
static int mul(int p, int k, int e, int f)
{
  int x = e / 2, s = e % 2, y = f / 2, t = f % 2;
  int ky = s ? (k * y) % p : y;
  return ((x + ky) % p) * 2 + (s ^ t);
}

static int order(int p, int k, int e)
{
  int r = e, n = 1;
  while (r != 0) { r = mul(p, k, r, e); n++; }
  return n;
}

/* is it a group: associative (identity and inverses follow, as it is
 * finite and cancellative) */
static int assoc(int p, int k)
{
  int a, b, c, n = 2 * p;
  for (a = 0; a < n; a++)
    for (b = 0; b < n; b++)
      for (c = 0; c < n; c++)
        if (mul(p, k, mul(p, k, a, b), c) != mul(p, k, a, mul(p, k, b, c))) return 0;
  return 1;
}

static int counts(int p, int k, int *by)   /* by[d] = elements of order d */
{
  int e, top = 0;
  memset(by, 0, sizeof(int) * (2 * p + 1));
  for (e = 0; e < 2 * p; e++) {
    int o = order(p, k, e);
    by[o]++;
    if (o > top) top = o;
  }
  return top;
}

static int check(void)
{
  int k, ks = 0, by[64];
  for (k = 1; k < 13; k++)
    if (k * k % 13 == 1) ks++;
  if (ks != 2 || !assoc(13, 1) || !assoc(13, 12)) return 1;
  if (counts(13, 1, by) != 26 || by[1] != 1 || by[2] != 1 || by[13] != 12 || by[26] != 12) return 1;
  if (counts(13, 12, by) != 13 || by[1] != 1 || by[2] != 13 || by[13] != 12) return 1;
  return 0;
}

static int isprime(int n) { int d; if (n < 2) return 0; for (d = 2; d * d <= n; d++) if (n % d == 0) return 0; return 1; }

int main(int argc, char **argv)
{
  int p = 13, k, d, by[2 * MAXP + 1];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    p = atoi(argv[1]);
    if (p < 3 || p > MAXP || !isprime(p)) {
      fprintf(stderr, "usage: fact39 [-c] [P]   (P an odd prime up to %d)\n", MAXP);
      return 2;
    }
  }
  if (p == 13) printf("fact 39: there are exactly two groups of order 26, Z26 and D13\n\n");
  printf("a group of order %d = 2 x %d has a of order %d and b of order 2, with\n"
         "b a b = a^k; b^2 = 1 needs k^2 = 1 (mod %d):\n\n", 2 * p, p, p, p);
  for (k = 1; k < p; k++)
    if (k * k % p == 1 || p <= 13)
      printf("  k = %2d   k^2 = %3d = %2d (mod %d)%s\n", k, k * k, k * k % p, p,
             k * k % p == 1 ? "   <- works" : "");
  printf("\nthe two groups, and how many elements have each order:\n\n");
  for (k = 1; k < p; k++) {
    int top, top2;
    if (k * k % p != 1) continue;
    top = counts(p, k, by);
    printf("  k = %2d: %s%d (%s)%s\n          ", k, k == 1 ? "Z" : "D", k == 1 ? 2 * p : p,
           k == 1 ? "cyclic, ab = ba" : "dihedral, b a b = a^-1",
           p > 50 || assoc(p, k) ? "" : "   NOT A GROUP");
    for (d = 1, top2 = 0; d <= top; d++)
      if (by[d]) printf("%s%d of order %d", top2++ ? ", " : "", by[d], d);
    printf("\n");
  }
  printf("\nonly Z%d has an element of order %d, so they are different groups\n", 2 * p, 2 * p);
  return 0;
}
