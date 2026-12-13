/* fact20.c - fact 20 of doc/facts.txt, as text.
 *
 *   The exceptional Lie group F4 has dimension 52 = 2 x 26 and a
 *   26-dimensional fundamental representation.
 *
 * The root system of F4 is 48 vectors in R^4: the 8 of the form +-e_i,
 * the 24 +-e_i +- e_j and the 16 (+-1/2, +-1/2, +-1/2, +-1/2). The group
 * has one dimension for each root and one for each of the 4 dimensions of
 * its maximal torus (the rank): 48 + 4 = 52. Weyl's formula gives the
 * dimension of the representation with highest weight w as the product
 * over the positive roots a of (w + rho, a) / (rho, a); for the four
 * fundamental weights it is 52, 1274, 273 and 26, and 26 is the smallest.
 * That one is the trace-free part of the 27-dimensional Albert algebra,
 * the 3x3 Hermitian matrices over the octonions: 3 real numbers on the
 * diagonal and 3 octonions of 8 numbers above it, 3 + 3 x 8 = 27, less
 * one for the trace (source: https://en.wikipedia.org/wiki/F4_(mathematics)).
 *
 *   ./fact20        show it: the roots, 48 + 4 = 52, the simple roots and
 *                   fundamental weights, and Weyl's formula for each
 *   ./fact20 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#define NR 48

static double root[NR][4], pos[NR / 2][4], simple[4][4], fund[4][4], rho[4];
static int nr, np;

static double dot(const double *a, const double *b)
{
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

static void roots(void)
{
  int i, j, s;
  nr = 0;
  for (i = 0; i < 4; i++)
    for (s = -1; s <= 1; s += 2) { memset(root[nr], 0, sizeof root[0]); root[nr++][i] = s; }
  for (i = 0; i < 4; i++)
    for (j = i + 1; j < 4; j++)
      for (s = 0; s < 4; s++) {
        memset(root[nr], 0, sizeof root[0]);
        root[nr][i] = s & 1 ? -1 : 1;
        root[nr++][j] = s & 2 ? -1 : 1;
      }
  for (s = 0; s < 16; s++, nr++)
    for (i = 0; i < 4; i++) root[nr][i] = s >> i & 1 ? -0.5 : 0.5;
}

static int isroot(const double *v)
{
  int i;
  for (i = 0; i < nr; i++)
    if (fabs(root[i][0] - v[0]) + fabs(root[i][1] - v[1]) + fabs(root[i][2] - v[2]) +
        fabs(root[i][3] - v[3]) < 1e-9) return 1;
  return 0;
}

/* the positive roots (those with a.t > 0), the simple ones (not a sum of
 * two positive ones) in the order of the Dynkin diagram o-o=>o-o, the
 * fundamental weights (2 (w_i, a_j) / (a_j, a_j) = 1 if i = j, else 0)
 * and rho, half the sum of the positive roots */
static void structure(void)
{
  static const double t[4] = { 8, 3, 2, 1 };
  double m[4][8], sm[4][4];
  int i, j, k, ns = 0, used[4] = { 0 }, cur = -1;
  np = 0;
  for (i = 0; i < nr; i++) if (dot(root[i], t) > 0) memcpy(pos[np++], root[i], sizeof pos[0]);
  for (i = 0; i < np; i++) {
    int sum = 0;
    for (j = 0; j < np && !sum; j++)
      for (k = j; k < np && !sum; k++) {
        double v[4];
        int c;
        for (c = 0; c < 4; c++) v[c] = pos[j][c] + pos[k][c];
        sum = fabs(v[0] - pos[i][0]) + fabs(v[1] - pos[i][1]) + fabs(v[2] - pos[i][2]) +
              fabs(v[3] - pos[i][3]) < 1e-9;
      }
    if (!sum && ns < 4) memcpy(sm[ns++], pos[i], sizeof sm[0]);
  }
  /* start at the long end of the chain and walk along it */
  for (i = 0; i < 4; i++) {
    int links = 0;
    for (j = 0; j < 4; j++) links += j != i && fabs(dot(sm[i], sm[j])) > 1e-9;
    if (links == 1 && dot(sm[i], sm[i]) > 1.5) cur = i;
  }
  for (k = 0; k < 4 && cur >= 0; k++) {
    memcpy(simple[k], sm[cur], sizeof simple[0]);
    used[cur] = 1;
    for (j = 0, i = cur, cur = -1; j < 4; j++)
      if (!used[j] && fabs(dot(sm[i], sm[j])) > 1e-9) cur = j;
  }
  /* solve for the weights: rows 2 a_j / (a_j, a_j), next to the identity */
  for (j = 0; j < 4; j++)
    for (k = 0; k < 8; k++)
      m[j][k] = k < 4 ? 2 * simple[j][k] / dot(simple[j], simple[j]) : (k - 4 == j);
  for (i = 0; i < 4; i++) {
    int p = i;
    for (j = i + 1; j < 4; j++) if (fabs(m[j][i]) > fabs(m[p][i])) p = j;
    for (k = 0; k < 8; k++) { double x = m[i][k]; m[i][k] = m[p][k]; m[p][k] = x; }
    for (j = 0; j < 4; j++) {
      double f = m[j][i] / m[i][i];
      if (j == i) continue;
      for (k = 0; k < 8; k++) m[j][k] -= f * m[i][k];
    }
  }
  for (i = 0; i < 4; i++)              /* w_i is column i of the inverse */
    for (k = 0; k < 4; k++) fund[i][k] = m[k][4 + i] / m[k][k];
  memset(rho, 0, sizeof rho);
  for (i = 0; i < np; i++) for (k = 0; k < 4; k++) rho[k] += pos[i][k] / 2;
}

static long weyl(const double *w)
{
  double d = 1, wr[4];
  int i, k;
  for (k = 0; k < 4; k++) wr[k] = w[k] + rho[k];
  for (i = 0; i < np; i++) d *= dot(wr, pos[i]) / dot(rho, pos[i]);
  return lround(d);
}

/* the size of the orbit of v under the reflections in the roots */
static double o[1200][4];
static int no;

static int inorbit(const double *u)
{
  int j;
  for (j = 0; j < no; j++)
    if (fabs(o[j][0] - u[0]) + fabs(o[j][1] - u[1]) + fabs(o[j][2] - u[2]) + fabs(o[j][3] - u[3]) < 1e-9)
      return 1;
  return 0;
}

static int orbit(const double *v)
{
  int i, r, k;
  no = 1;
  memcpy(o[0], v, sizeof o[0]);
  for (i = 0; i < no; i++)
    for (r = 0; r < nr; r++) {
      double c = 2 * dot(o[i], root[r]) / dot(root[r], root[r]), u[4];
      for (k = 0; k < 4; k++) u[k] = o[i][k] - c * root[r][k];
      if (!inorbit(u) && no < 1200) memcpy(o[no++], u, sizeof u);
    }
  return no;
}

/* the multiplicity of the weight 0 in the representation with highest
 * weight w4, by Freudenthal's formula: its other weights are the orbit of
 * w4, each once, so only k = 1 and the positive roots in the orbit count */
static double zero_mult(void)
{
  double lam[4], sum = 0;
  int i, k;
  orbit(fund[3]);
  for (k = 0; k < 4; k++) lam[k] = fund[3][k] + 2 * rho[k];
  for (i = 0; i < np; i++)
    if (inorbit(pos[i])) sum += 2 * dot(pos[i], pos[i]);
  return sum / dot(lam, fund[3]);
}

static const char *vec(const double *v)
{
  static char buf[4][64];
  static int which;
  char *b = buf[which++ % 4];
  int k, len = 1;
  b[0] = '(';
  for (k = 0; k < 4; k++) {
    double x = v[k];
    if (fabs(x - lround(x)) < 1e-9) len += sprintf(b + len, "%s%ld", k ? ", " : "", lround(x));
    else len += sprintf(b + len, "%s%ld/2", k ? ", " : "", lround(2 * x));
  }
  strcpy(b + len, ")");
  return b;
}

static int check(void)
{
  static const long want[4] = { 52, 1274, 273, 26 };
  int i, j, k, longr = 0;
  roots();
  structure();
  if (nr != 48 || np != 24 || nr + 4 != 52 || 3 + 3 * 8 - 1 != 26) return 1;
  /* it is a root system: Cartan numbers whole, closed under reflection */
  for (i = 0; i < nr; i++) {
    longr += dot(root[i], root[i]) > 1.5;
    for (j = 0; j < nr; j++) {
      double c = 2 * dot(root[j], root[i]) / dot(root[i], root[i]), u[4];
      if (fabs(c - lround(c)) > 1e-9) return 1;
      for (k = 0; k < 4; k++) u[k] = root[j][k] - c * root[i][k];
      if (!isroot(u)) return 1;
    }
  }
  if (longr != 24) return 1;
  for (i = 0; i < 4; i++) if (weyl(fund[i]) != want[i]) return 1;
  /* a second way to 52: the highest root is w1, so its representation is
   * the group acting on itself, one dimension per root and 4 more */
  if (weyl(fund[0]) != nr + 4 || !isroot(fund[0])) return 1;
  /* and the 26: the short roots are the orbit of w4 (24), with 0 twice */
  if (orbit(fund[3]) != 24 || fabs(zero_mult() - 2) > 1e-9 || 24 + 2 != weyl(fund[3])) return 1;
  return 0;
}

int main(int argc, char **argv)
{
  static const char *kind[3] = { "+-e_i", "+-e_i +- e_j", "(+-1/2, +-1/2, +-1/2, +-1/2)" };
  long d[4];
  int i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    fputs("usage: fact20 [-c]\n", stderr);
    return 2;
  }
  roots();
  structure();
  printf("fact 20: the exceptional Lie group F4 has dimension 52 = 2 x 26 and\n"
         "a 26-dimensional fundamental representation\n"
         "(source: https://en.wikipedia.org/wiki/F4_(mathematics))\n\n");
  printf("the roots of F4 in R^4:\n");
  printf("  %2d of the form %s\n  %2d of the form %s\n  %2d of the form %s\n", 8, kind[0], 24,
         kind[1], 16, kind[2]);
  printf("  %d roots, %d positive; with the rank 4: dimension %d + 4 = %d = 2 x 26\n\n", nr, np,
         nr, nr + 4);

  printf("simple roots (Dynkin diagram a1 - a2 => a3 - a4) and fundamental weights:\n");
  for (i = 0; i < 4; i++)
    printf("  a%d = %-26s %s   w%d = %s\n", i + 1, vec(simple[i]),
           dot(simple[i], simple[i]) > 1.5 ? "long " : "short", i + 1, vec(fund[i]));
  printf("  rho = half the sum of the positive roots = %s\n", vec(rho));
  printf("\nWeyl: dim = product over the 24 positive roots a of (w + rho, a) / (rho, a)\n");
  for (i = 0; i < 4; i++) {
    d[i] = weyl(fund[i]);
    printf("  w%d: %5ld%s\n", i + 1, d[i], d[i] == 26 ? "   <- the smallest" :
           i == 0 ? "   = 48 + 4, F4 acting on itself" : "");
  }
  printf("\nthe 26: 3x3 Hermitian matrices over the octonions (the Albert algebra)\n"
         "have 3 real diagonal entries and 3 octonions of 8 numbers above it,\n"
         "3 + 3 x 8 = 27; F4 keeps the trace, and acts on the %ld with trace 0\n", d[3]);
  printf("its weights: the %d short roots (the orbit of w4 under reflections),\n", orbit(fund[3]));
  printf("each once, and 0 with multiplicity %g (Freudenthal's formula): %d + %g = %ld\n",
         zero_mult(), 24, zero_mult(), d[3]);
  return 0;
}
