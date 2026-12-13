/* fact40.c - fact 40 of doc/facts.txt, as text.
 *
 *   In the heterotic string, the left-moving waves are a bosonic string
 *   in 26 dimensions and the right-moving ones a superstring in 10; the
 *   extra 26 - 10 = 16 dimensions are curled up on an even self-dual
 *   lattice.
 *
 * Even self-dual lattices (every vector has even length squared, and
 * the lattice is its own dual) exist only in dimensions that are
 * multiples of 8, and in 16 there are just two: E8 + E8 and D16+. Each
 * has 480 vectors of length squared 2, the roots, and 480 + 16 = 496 is
 * the dimension of the gauge group: E8 x E8 (2 x 248) or SO(32)
 * (32 x 31 / 2). (Source: Wikipedia, Heterotic string theory.)
 *
 *   ./fact40        show it: 26 = 10 + 16, the roots of E8 and of D16
 *                   counted one by one, and the two 496s
 *   ./fact40 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* roots of E8, in doubled coordinates: all of +-2 in two places
 * (D8), or all of +-1 with an even number of minus signs */
static int e8_roots(void)
{
  int n = 0, i, j, s, m;
  for (i = 0; i < 8; i++)
    for (j = i + 1; j < 8; j++) n += 4;
  for (m = 0; m < 256; m++) {
    for (s = 0, i = 0; i < 8; i++) s += m >> i & 1;
    if (s % 2 == 0) n++;
  }
  return n;
}

/* the same, by brute force: every vector with doubled coordinates in
 * -2..2, all even or all odd, coordinate sum = 0 (mod 4) and length
 * squared 2 (8 doubled) */
static int e8_brute(void)
{
  int v[8], n = 0, k, i;
  for (k = 0; k < 390625; k++) {          /* 5^8 */
    int t = k, sq = 0, sum = 0, odd = 0;
    for (i = 0; i < 8; i++) { v[i] = t % 5 - 2; t /= 5; }
    for (i = 0; i < 8; i++) { sq += v[i] * v[i]; sum += v[i]; odd += v[i] & 1; }
    if (sq == 8 && (odd == 0 || odd == 8) && ((sum % 4) + 4) % 4 == 0) n++;
  }
  return n;
}

/* determinant of the E8 Cartan matrix, by elimination in fractions */
static long e8_det(void)
{
  static const int C[8][8] = {
    { 2,-1, 0, 0, 0, 0, 0, 0}, {-1, 2,-1, 0, 0, 0, 0, 0}, { 0,-1, 2,-1, 0, 0, 0,-1},
    { 0, 0,-1, 2,-1, 0, 0, 0}, { 0, 0, 0,-1, 2,-1, 0, 0}, { 0, 0, 0, 0,-1, 2,-1, 0},
    { 0, 0, 0, 0, 0,-1, 2, 0}, { 0, 0,-1, 0, 0, 0, 0, 2} };
  double a[8][8], d = 1;
  int i, j, k;
  for (i = 0; i < 8; i++) for (j = 0; j < 8; j++) a[i][j] = C[i][j];
  for (i = 0; i < 8; i++) {
    d *= a[i][i];
    for (j = i + 1; j < 8; j++) {
      double f = a[j][i] / a[i][i];
      for (k = i; k < 8; k++) a[j][k] -= f * a[i][k];
    }
  }
  return (long)(d + (d > 0 ? 0.5 : -0.5));
}

static int check(void)
{
  int e8 = e8_roots(), d16 = 2 * 16 * 15;
  return !(26 - 10 == 16 && 16 % 8 == 0 && e8 == 240 && e8_brute() == 240 && e8_det() == 1 &&
           2 * e8 == 480 && d16 == 480 && 2 * (240 + 8) == 496 && 32 * 31 / 2 == 496 &&
           480 + 16 == 496);
}

int main(int argc, char **argv)
{
  int e8;
  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  e8 = e8_roots();
  printf("fact 40: the heterotic string: left movers in 26 dimensions, right movers in 10,\n"
         "and the extra 16 curled up on an even self-dual lattice\n\n");
  printf("  26 - 10 = 16, a multiple of 8, as every even self-dual lattice's dimension is\n\n");
  printf("the two such lattices in 16 dimensions, and their roots (length squared 2):\n\n");
  printf("  E8: +-e_i +-e_j (4 x C(8,2) = 112) and (+-1/2, ..., +-1/2) with an even\n"
         "      number of minus signs (128): %d roots; the Cartan matrix has determinant %ld,\n"
         "      so E8 is self-dual\n", e8, e8_det());
  printf("  E8 + E8:  2 x %d = %d roots\n", e8, 2 * e8);
  printf("  D16+: +-e_i +-e_j in 16 dimensions, 4 x C(16,2) = %d roots\n\n", 2 * 16 * 15);
  printf("roots + 16 dimensions = the gauge group:\n\n");
  printf("  E8 x E8:  480 + 16 = 496 = 2 x 248\n");
  printf("  SO(32):   480 + 16 = 496 = 32 x 31 / 2\n");
  return 0;
}
