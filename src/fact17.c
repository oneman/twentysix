/* fact17.c - fact 17 of doc/facts.txt, as text.
 *
 *   Two of the 13 Archimedean solids have 26 faces: the
 *   rhombicuboctahedron and the truncated cuboctahedron.
 *
 * An Archimedean solid has regular faces and every vertex alike, so it is
 * given by the faces around one vertex, its vertex configuration: 3.4.4.4
 * is a triangle and three squares. The angles at a vertex fall short of
 * 360 degrees by 360 (2 - sum(1 - 2/k)) / 2, and the shortfalls of all
 * the vertices add up to 720 degrees (Descartes), so there are
 * V = 4 / (2 - sum(1 - 2/k)) vertices, V m / k faces of k sides when a
 * vertex has m of them, and V d / 2 edges for d faces at a vertex. Only
 * 3.4.4.4 (8 triangles, 18 squares; 24 vertices, 48 edges) and 4.6.8
 * (12 squares, 8 hexagons, 6 octagons; 48 vertices, 72 edges) give 26.
 * Both are also built from coordinates: every permutation and change of
 * sign of (1, 1, 1 + sqrt2) and of (1, 1 + sqrt2, 1 + 2 sqrt2); the
 * edges are the closest pairs and the faces the planes that touch.
 *
 *   ./fact17        show it: the 13 solids from their vertex configurations,
 *                   Euler's V - E + F = 2 for each, and the two with 26
 *                   faces built from coordinates
 *   ./fact17 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAXV 48

static const struct { const char *name; int conf[6]; } solid[13] = {
  { "truncated tetrahedron", { 3, 6, 6 } },
  { "cuboctahedron", { 3, 4, 3, 4 } },
  { "truncated cube", { 3, 8, 8 } },
  { "truncated octahedron", { 4, 6, 6 } },
  { "rhombicuboctahedron", { 3, 4, 4, 4 } },
  { "truncated cuboctahedron", { 4, 6, 8 } },
  { "snub cube", { 3, 3, 3, 3, 4 } },
  { "icosidodecahedron", { 3, 5, 3, 5 } },
  { "truncated dodecahedron", { 3, 10, 10 } },
  { "truncated icosahedron", { 5, 6, 6 } },
  { "rhombicosidodecahedron", { 3, 4, 5, 4 } },
  { "truncated icosidodecahedron", { 4, 6, 10 } },
  { "snub dodecahedron", { 3, 3, 3, 3, 5 } },
};

struct count { long v, e, f, fk[11]; };

static long gcd(long a, long b) { while (b) { long t = a % b; a = b; b = t; } return a < 0 ? -a : a; }

/* V, E and F from the vertex configuration, in exact fractions */
static void fromconf(const int *conf, struct count *c)
{
  long num = 0, den = 1, g;
  int i, d = 0;
  for (i = 0; i < 6 && conf[i]; i++, d++) {     /* sum of (k - 2) / k */
    num = num * conf[i] + (conf[i] - 2) * den;
    den *= conf[i];
    g = gcd(num, den); num /= g; den /= g;
  }
  c->v = 4 * den / (2 * den - num);             /* 4 / (2 - num/den) */
  c->e = c->v * d / 2;
  c->f = 0;
  memset(c->fk, 0, sizeof c->fk);
  for (i = 0; i < d; i++) c->fk[conf[i]]++;     /* m_k */
  for (i = 3; i <= 10; i++) {
    c->fk[i] = c->fk[i] * c->v / i;
    c->f += c->fk[i];
  }
}

static double pt[MAXV][3];
static int npt;

/* every permutation and sign change of (a, b, c), without repeats */
static void build(double a, double b, double c)
{
  static const int perm[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 },
                                  { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
  double x[3] = { a, b, c };
  int p, s, i, j;
  npt = 0;
  for (p = 0; p < 6; p++)
    for (s = 0; s < 8; s++) {
      double q[3];
      for (i = 0; i < 3; i++) q[i] = x[perm[p][i]] * (s >> i & 1 ? -1 : 1);
      for (j = 0; j < npt; j++)
        if (fabs(pt[j][0] - q[0]) + fabs(pt[j][1] - q[1]) + fabs(pt[j][2] - q[2]) < 1e-9) break;
      if (j == npt && npt < MAXV) memcpy(pt[npt++], q, sizeof q);
    }
}

static double dist(int i, int j)
{
  double dx = pt[i][0] - pt[j][0], dy = pt[i][1] - pt[j][1], dz = pt[i][2] - pt[j][2];
  return sqrt(dx * dx + dy * dy + dz * dz);
}

/* V, E (closest pairs) and the faces (planes with every point on one
 * side) of the hull of pt; returns the edge length */
static double hull(struct count *c)
{
  unsigned long long face[200];
  int nf = 0, i, j, k, l;
  double best = 1e9;
  memset(c, 0, sizeof *c);
  c->v = npt;
  for (i = 0; i < npt; i++)
    for (j = i + 1; j < npt; j++) if (dist(i, j) < best) best = dist(i, j);
  for (i = 0; i < npt; i++)
    for (j = i + 1; j < npt; j++) c->e += fabs(dist(i, j) - best) < 1e-9;
  for (i = 0; i < npt; i++)
    for (j = i + 1; j < npt; j++)
      for (k = j + 1; k < npt; k++) {
        double u[3], v[3], n[3], d;
        int above = 0, below = 0, m;
        unsigned long long on = 0;
        for (m = 0; m < 3; m++) { u[m] = pt[j][m] - pt[i][m]; v[m] = pt[k][m] - pt[i][m]; }
        n[0] = u[1] * v[2] - u[2] * v[1]; n[1] = u[2] * v[0] - u[0] * v[2];
        n[2] = u[0] * v[1] - u[1] * v[0];
        if (fabs(n[0]) + fabs(n[1]) + fabs(n[2]) < 1e-9) continue;
        for (l = 0; l < npt; l++) {
          d = n[0] * (pt[l][0] - pt[i][0]) + n[1] * (pt[l][1] - pt[i][1]) +
              n[2] * (pt[l][2] - pt[i][2]);
          if (d > 1e-9) above++;
          else if (d < -1e-9) below++;
          else on |= 1ULL << l;
        }
        if (above && below) continue;
        for (m = 0; m < nf && face[m] != on; m++) ;
        if (m == nf && nf < 200) {
          int sides = 0;
          face[nf++] = on;
          for (l = 0; l < npt; l++) sides += on >> l & 1;
          if (sides <= 10) c->fk[sides]++;
          c->f++;
        }
      }
  return best;
}

static void faces(const struct count *c, char *buf, size_t n)
{
  static const char *poly[11] = { 0, 0, 0, "triangles", "squares", "pentagons", "hexagons", 0,
                                  "octagons", 0, "decagons" };
  int k, len = 0;
  buf[0] = 0;
  for (k = 3; k <= 10; k++)
    if (c->fk[k]) len += snprintf(buf + len, n - len, "%s%ld %s", len ? " + " : "", c->fk[k], poly[k]);
}

static int check(void)
{
  struct count c, h;
  int i, with26 = 0;
  double r2 = sqrt(2);
  for (i = 0; i < 13; i++) {
    fromconf(solid[i].conf, &c);
    if (c.v - c.e + c.f != 2) return 1;
    if (c.f == 26) with26 |= 1 << i;
  }
  if (with26 != (1 << 4 | 1 << 5)) return 1;
  fromconf(solid[4].conf, &c);
  build(1, 1, 1 + r2);
  hull(&h);
  if (c.v != 24 || c.e != 48 || h.v != 24 || h.e != 48 || h.f != 26 || h.fk[3] != 8 ||
      h.fk[4] != 18 || c.fk[3] != 8 || c.fk[4] != 18)
    return 1;
  fromconf(solid[5].conf, &c);
  build(1, 1 + r2, 1 + 2 * r2);
  hull(&h);
  if (c.v != 48 || c.e != 72 || h.v != 48 || h.e != 72 || h.f != 26 || h.fk[4] != 12 ||
      h.fk[6] != 8 || h.fk[8] != 6 || c.fk[4] != 12 || c.fk[6] != 8 || c.fk[8] != 6)
    return 1;
  return 0;
}

int main(int argc, char **argv)
{
  struct count c, h;
  int i, j;
  char cf[32], fb[160];
  double r2 = sqrt(2), len;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    fputs("usage: fact17 [-c]\n", stderr);
    return 2;
  }
  printf("fact 17: two of the 13 Archimedean solids have 26 faces: the\n"
         "rhombicuboctahedron and the truncated cuboctahedron\n\n");
  printf("from the k-gons at one vertex: V = 4 / (2 - sum(1 - 2/k)) vertices,\n"
         "V m / k faces with k sides when m of them meet at a vertex, and\n"
         "E = V d / 2 edges when d faces meet at a vertex\n\n");
  printf("   %-28s %-9s %4s %4s %4s  V-E+F  faces\n", "solid", "vertex", "V", "E", "F");
  for (i = 0; i < 13; i++) {
    int l = 0;
    fromconf(solid[i].conf, &c);
    for (j = 0; j < 6 && solid[i].conf[j]; j++)
      l += snprintf(cf + l, sizeof cf - l, "%s%d", j ? "." : "", solid[i].conf[j]);
    faces(&c, fb, sizeof fb);
    printf("%s %-28s %-9s %4ld %4ld %4ld  %5ld  %s\n", c.f == 26 ? "->" : "  ", solid[i].name, cf,
           c.v, c.e, c.f, c.v - c.e + c.f, fb);
  }

  printf("\nbuilt from coordinates (edges: the closest pairs; faces: the planes\n"
         "through three corners with all the others on one side):\n\n");
  for (i = 0; i < 2; i++) {
    if (i == 0) build(1, 1, 1 + r2);
    else build(1, 1 + r2, 1 + 2 * r2);
    len = hull(&h);
    faces(&h, fb, sizeof fb);
    printf("%s, every permutation and sign of\n  %s:\n", solid[4 + i].name,
           i ? "(1, 1 + sqrt2, 1 + 2 sqrt2) = (1, 2.414, 3.828)" : "(1, 1, 1 + sqrt2) = (1, 1, 2.414)");
    printf("  V = %ld corners, E = %ld edges of length %.6f, F = %ld faces:\n  %s\n",
           h.v, h.e, len, h.f, fb);
    printf("  V - E + F = %ld - %ld + %ld = %ld\n\n", h.v, h.e, h.f, h.v - h.e + h.f);
  }
  printf("8 + 18 = 26 and 12 + 8 + 6 = 26\n");
  return 0;
}
