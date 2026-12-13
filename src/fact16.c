/* fact16.c - fact 16 of doc/facts.txt, as text.
 *
 *   A cube has 26 proper faces: 8 corners + 12 edges + 6 faces.
 *
 * Those are the same 6/12/8 as the neighbours of fact 15: the step
 * (dx, dy, dz), each -1 0 1, from the middle of a cube points at the
 * middle of one face (one nonzero), edge (two) or corner (three). The 26
 * directions pair up, v with -v, into 13 lines through the middle: 3 face
 * axes, 6 edge axes and 4 corner axes. Read with -1 = 2 they are the 26
 * nonzero vectors of F3^3, the 3-element field, and the 13 axes are the
 * 13 points of the projective plane PG(2,3), which has 13 lines of 4
 * points with every two points on exactly one line. An n-cube has
 * C(n,k) 2^(n-k) faces of dimension k, 3^n - 1 below its whole self.
 *
 *   ./fact16        show it: the faces of the cube by dimension, the 13
 *                   axes, and the points and lines of PG(2,3), checked
 *   ./fact16 N      the faces of the N-cube, its (3^N - 1)/2 axes and
 *                   the points and lines of PG(N-1,3) (N from 1 to 10;
 *                   the plane is checked up to N = 6)
 *   ./fact16 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 10
#define MAXPG 6
#define MAXP 364      /* (3^6 - 1) / 2 */

static long ipow(long b, int e) { long r = 1; while (e-- > 0) r *= b; return r; }
static long choose(int n, int k)
{
  long r = 1;
  int i;
  for (i = 1; i <= k; i++) r = r * (n - k + i) / i;
  return r;
}

static int pt[MAXP][MAXPG];   /* the points, first nonzero coordinate 1 */
static int np;

static void points(int n)
{
  long s;
  np = 0;
  for (s = 1; s < ipow(3, n); s++) {
    int d[MAXPG], i, lead = 0;
    long t = s;
    for (i = 0; i < n; i++) { d[i] = (int)(t % 3); t /= 3; }
    for (i = n - 1; i >= 0 && !lead; i--) if (d[i]) lead = d[i];
    if (lead != 1) continue;                    /* one of v and -v = 2v */
    memcpy(pt[np++], d, sizeof d);
  }
}

/* the index of the point a v + b w, scaled so it leads with 1 */
static int find(int n, const int *v, const int *w, int a, int b)
{
  int u[MAXPG], i, lead = 0, j;
  for (i = 0; i < n; i++) u[i] = (a * v[i] + b * w[i]) % 3;
  for (i = n - 1; i >= 0 && !lead; i--) if (u[i]) lead = u[i];
  for (i = 0; i < n; i++) u[i] = u[i] * lead % 3;    /* 2 x 2 = 1 */
  for (j = 0; j < np; j++)
    if (!memcmp(u, pt[j], n * sizeof(int))) return j;
  return -1;
}

/* check that every two points lie on one line of 4; returns the number of
 * lines, or -1. A line is {p, q, p + q, p - q}. */
static long lines(int n)
{
  static unsigned char seen[MAXP][MAXP];
  long nl = 0;
  int i, j, k;
  memset(seen, 0, sizeof seen);
  for (i = 0; i < np; i++)
    for (j = i + 1; j < np; j++) {
      int l[4] = { i, j, find(n, pt[i], pt[j], 1, 1), find(n, pt[i], pt[j], 1, 2) }, a, b;
      if (seen[i][j]) continue;
      nl++;
      for (a = 0; a < 4; a++)
        for (b = 0; b < 4; b++) {
          if (l[a] < 0 || (a != b && l[a] == l[b])) return -1;
          if (a != b) {
            if (seen[l[a]][l[b]]) return -1;     /* two lines through two points */
            seen[l[a]][l[b]] = 1;
          }
        }
    }
  for (i = 0; i < np; i++)
    for (j = 0; j < np; j++)
      if (i != j && !seen[i][j]) return -1;
  k = np * (np - 1) / 12;
  return nl == k ? nl : -1;
}

static int weight(int n, const int *v) { int i, k = 0; for (i = 0; i < n; i++) k += v[i] != 0; return k; }

static void vec(int n, const int *v)
{
  int i;
  putchar('(');
  for (i = n - 1; i >= 0; i--) printf("%s%2d", i == n - 1 ? "" : ",", v[i] == 2 ? -1 : v[i]);
  putchar(')');
}

static int check(void)
{
  int by[4] = { 0, 0, 0, 0 }, ax[4] = { 0, 0, 0, 0 }, i, s, p;
  long sum = 0;
  /* the faces of [0,1]^3 as strings over {0, 1, *}, * a free coordinate,
   * not all three free; the number of stars is the dimension */
  for (s = 0; s < 27; s++) {
    int t = s, stars = 0;
    for (i = 0; i < 3; i++) { stars += t % 3 == 2; t /= 3; }
    if (stars < 3) by[stars]++;
  }
  for (i = 0; i < 3; i++) sum += choose(3, i) * ipow(2, 3 - i);
  if (by[0] != 8 || by[1] != 12 || by[2] != 6 || sum != 26) return 1;
  points(3);
  for (p = 0; p < np; p++) ax[weight(3, pt[p])]++;
  if (np != 13 || ax[1] != 3 || ax[2] != 6 || ax[3] != 4) return 1;
  if (lines(3) != 13) return 1;
  /* and each of the 13 lines a.v = 0 holds 4 points, each point on 4 */
  for (p = 0; p < np; p++) {
    int on = 0, q;
    for (q = 0; q < np; q++)
      on += (pt[p][0] * pt[q][0] + pt[p][1] * pt[q][1] + pt[p][2] * pt[q][2]) % 3 == 0;
    if (on != 4) return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int n = 3, k, p, q;
  long total = 0;
  static const char *name3[] = { "corners", "edges", "faces" };

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact16 [-c] [N]   (N from 1 to %d dimensions)\n", MAXN);
      return 2;
    }
    n = (int)a;
  }

  if (n == 3) printf("fact 16: a cube has 26 proper faces: 8 corners + 12 edges + 6 faces\n\n");
  else printf("the %d-cube has %ld proper faces, 3^%d - 1\n\n", n, ipow(3, n) - 1, n);

  printf("faces of dimension k: C(%d,k) x 2^(%d-k)\n", n, n);
  for (k = 0; k < n; k++) {
    long f = choose(n, k) * ipow(2, n - k);
    total += f;
    printf("  k = %d: %8ld = %ld x %ld", k, f, choose(n, k), ipow(2, n - k));
    if (n == 3) printf("   %s", name3[k]);
    putchar('\n');
  }
  printf("  total  %8ld = 3^%d - 1 (with the whole cube itself, 3^%d)\n\n", total, n, n);

  printf("from the middle, each proper face is a step of -1, 0 or 1 in every\n"
         "coordinate, not all 0; v and -v give %ld ax%s through the middle:\n",
         (ipow(3, n) - 1) / 2, n == 1 ? "is" : "es");
  for (k = 1; k <= n; k++)
    printf("  %ld ax%s with %d nonzero coordinate%s%s\n", choose(n, k) * ipow(2, k - 1),
           n == 1 ? "is" : "es", k, k == 1 ? "" : "s",
           n != 3 ? "" : k == 1 ? " (face axes)" : k == 2 ? " (edge axes)" : " (corner axes)");

  if (n < 2) return 0;
  if (n > MAXPG) {
    printf("\nthey are the points of the projective space PG(%d,3)\n", n - 1);
    return 0;
  }
  points(n);
  printf("\nwith -1 = 2 the axes are the %d points of PG(%d,3) over the field F3;\n", np, n - 1);
  if (n == 3) {
    printf("the line a.v = 0 (mod 3) through the points v, for each of the 13 a:\n\n");
    for (p = 0; p < np; p++) {
      int on = 0;
      printf("  a = ");
      vec(3, pt[p]);
      printf(":");
      for (q = 0; q < np; q++)
        if ((pt[p][0] * pt[q][0] + pt[p][1] * pt[q][1] + pt[p][2] * pt[q][2]) % 3 == 0) {
          printf(" ");
          vec(3, pt[q]);
          on++;
        }
      printf("%s\n", on == 4 ? "" : "   (not 4!)");
    }
    putchar('\n');
  }
  {
    long nl = lines(n);
    if (nl < 0) printf("the lines do NOT check out\n");
    else printf("checked: %ld line%s of 4 points, and every two points on exactly one\n", nl,
                nl == 1 ? "" : "s");
  }
  if (n == 3) printf("\n3 + 6 + 4 = 13 axes, 2 x 13 = 26 directions, 6 + 12 + 8 = 26 faces\n");
  return 0;
}
