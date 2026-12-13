/* fact15.c - fact 15 of doc/facts.txt, as text.
 *
 *   A cube in a 3D grid has 26 neighbours: 6 across a face, 12 across
 *   an edge and 8 at a corner, 3^3 - 1 = 26.
 *
 * A neighbour is a step (dx, dy, dz) with each of dx dy dz in -1 0 1,
 * not all 0: 3^3 - 1 = 26 steps. With k of them nonzero the two cubes
 * share a square (k = 1), an edge (k = 2) or a corner (k = 3), and there
 * are C(3,k) 2^k of each: 6, 12, 8. This is "26-connectivity" in digital
 * topology, and the 26 small cubes on the outside of a 3x3x3 puzzle cube.
 * In n dimensions there are 3^n - 1 neighbours: 2, 8, 26, 80, ...
 *
 *   ./fact15        show it: the 26 steps, sorted by what they share
 *   ./fact15 N      the same in N dimensions (the steps are listed up to
 *                   N = 4, after that only counted)
 *   ./fact15 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 12
#define LIST 4

static long ipow(long b, int e) { long r = 1; while (e-- > 0) r *= b; return r; }

static long choose(int n, int k)
{
  long r = 1;
  int i;
  for (i = 1; i <= k; i++) r = r * (n - k + i) / i;
  return r;
}

/* step number s of 3^n as digits -1 0 1; returns how many are nonzero */
static int step(long s, int n, int *d)
{
  int i, k = 0;
  for (i = 0; i < n; i++) {
    d[i] = (int)(s % 3) - 1;
    s /= 3;
    if (d[i]) k++;
  }
  return k;
}

/* count the steps by how many coordinates are nonzero; returns the total */
static long count(int n, long *by)
{
  long s, total = 0;
  int d[MAXN], k;
  for (k = 0; k <= n; k++) by[k] = 0;
  for (s = 0; s < ipow(3, n); s++) {
    k = step(s, n, d);
    if (k) { by[k]++; total++; }
  }
  return total;
}

static const char *shares(int n, int k)
{
  static char buf[64];
  if (n == 3) return k == 1 ? "a face (square)" : k == 2 ? "an edge" : "a corner";
  if (n == 1) return "an end point";
  if (n - k == 0) return "a corner";
  if (n - k == 1) return "an edge";
  if (n - k == 2) return "a square";
  snprintf(buf, sizeof buf, "a %d-dimensional face", n - k);
  return buf;
}

static int check(void)
{
  long by[MAXN + 1], total;
  int n, k, x, y, z, outside = 0, cheb = 0;

  total = count(3, by);
  if (total != 26 || by[1] != 6 || by[2] != 12 || by[3] != 8) return 1;
  /* a second way: the cells of the 3x3x3 puzzle cube that touch its
   * outside, and the cells at chessboard distance 1 from the middle */
  for (x = 0; x < 3; x++)
    for (y = 0; y < 3; y++)
      for (z = 0; z < 3; z++) {
        int dx = abs(x - 1), dy = abs(y - 1), dz = abs(z - 1), m = dx;
        if (x == 0 || x == 2 || y == 0 || y == 2 || z == 0 || z == 2) outside++;
        if (dy > m) m = dy;
        if (dz > m) m = dz;
        if (m == 1) cheb++;
      }
  if (outside != 26 || cheb != 26) return 1;
  /* and in every dimension the split is C(n,k) 2^k, summing to 3^n - 1 */
  for (n = 1; n <= 8; n++) {
    long sum = 0;
    total = count(n, by);
    for (k = 1; k <= n; k++) {
      if (by[k] != choose(n, k) * ipow(2, k)) return 1;
      sum += by[k];
    }
    if (sum != total || total != ipow(3, n) - 1) return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  long by[MAXN + 1], total, s;
  int n = 3, k, i, d[MAXN];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact15 [-c] [N]   (N from 1 to %d dimensions)\n", MAXN);
      return 2;
    }
    n = (int)a;
  }
  total = count(n, by);

  if (n == 3)
    printf("fact 15: a cube in a 3D grid has 26 neighbours: 6 across a face,\n"
           "12 across an edge and 8 at a corner, 3^3 - 1 = 26\n\n");
  else
    printf("a cell of a %dD grid has %ld neighbours, 3^%d - 1 = %ld\n\n", n, total, n, total);
  printf("a neighbour is a step with every coordinate -1, 0 or 1, not all 0;\n"
         "with k coordinates nonzero the two cells share %s\n\n",
         n == 3 ? "a face, an edge or a corner" : "a face of dimension n - k");

  for (k = 1; k <= n; k++) {
    printf("k = %d: %3ld share %-26s C(%d,%d) x 2^%d = %ld x %ld\n", k, by[k],
           shares(n, k), n, k, k, choose(n, k), ipow(2, k));
    if (n > LIST) continue;
    for (s = 0, i = 0; s < ipow(3, n); s++) {
      int j;
      if (step(s, n, d) != k) continue;
      printf("%s(", i % 6 == 0 ? "    " : " ");
      for (j = n - 1; j >= 0; j--) printf("%s%2d", j == n - 1 ? "" : ",", d[j]);
      printf(")");
      if (++i % 6 == 0) putchar('\n');
    }
    if (i % 6) putchar('\n');
  }

  printf("\n");
  for (k = 1; k <= n; k++) printf("%s%ld", k == 1 ? "" : " + ", by[k]);
  printf(" = %ld = 3^%d - 1\n", total, n);
  if (n == 3)
    printf("\nthe same 26 are the small cubes on the outside of a 3x3x3 puzzle cube:\n"
           "6 centres, 12 edge pieces and 8 corner pieces around the hidden middle one\n");
  printf("\nin 1 to 6 dimensions:");
  for (i = 1; i <= 6; i++) printf(" %ld", ipow(3, i) - 1);
  printf("\n");
  return 0;
}
