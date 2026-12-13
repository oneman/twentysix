/* fact19.c - fact 19 of doc/facts.txt, as text.
 *
 *   Bosonic string theory works only in 26 spacetime dimensions,
 *   25 of space and 1 of time.
 *
 * Source: https://en.wikipedia.org/wiki/Bosonic_string_theory : Weyl
 * symmetry is broken on quantization, and the conformal anomaly cancels
 * only in the critical dimension 26. The numbers here are computed:
 *
 * A string in D dimensions vibrates in D - 2 transverse directions, and
 * mode n of each has zero-point energy n/2, so the vacuum gets
 * (D-2)/2 x (1 + 2 + 3 + ...). Regularized, sum n e^(-n eps) =
 * 1/eps^2 - 1/12 + O(eps^2): dropping the divergent 1/eps^2 leaves
 * zeta(-1) = -1/12, and the vacuum energy is -(D-2)/24 = -a. The first
 * excited open string is a vector with only D - 2 components, so Lorentz
 * invariance needs it massless, M^2 = (1 - a)/alpha' = 0: a = 1, D = 26.
 * The same D in the other language: D free bosons have central charge D,
 * the reparametrization ghosts (b, c of weights 2, -1) have -26, and the
 * total D - 26 must vanish.
 *
 *   ./fact19        show it: the regularized sum, a = (D-2)/24 for D = 2
 *                   to 30, and the central charges
 *   ./fact19 D      the same numbers for D dimensions (2 to 1000)
 *   ./fact19 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* sum n e^(-n eps) term by term (compensated), until the terms are
 * negligible */
static long double direct(long double eps)
{
  long double s = 0, c = 0, t, y;
  long n;
  for (n = 1; (t = n * expl(-n * eps)) > 1e-30L || n * eps < 1; n++) {
    y = t - c;
    c = (s + y) - s - y;
    s += y;
  }
  return s;
}

/* the same sum in closed form: x / (1 - x)^2 with x = e^-eps */
static double closed(double eps)
{
  double x = exp(-eps);
  return x / ((1 - x) * (1 - x));
}

/* Abel sum of 1 - 2 + 3 - 4 + ... = x / (1 + x)^2 at x -> 1 */
static double abel(double x) { return x / ((1 + x) * (1 + x)); }

/* central charge of a b,c ghost pair with weights lambda, 1 - lambda */
static int ghost_c(int lambda) { return -2 * (6 * lambda * lambda - 6 * lambda + 1); }

static double a_of(int d) { return (d - 2) / 24.0; }

static int check(void)
{
  static const double eps[] = { 0.1, 0.01, 0.001 };
  int i, d, ok = 1, found = 0;
  for (i = 0; i < 3; i++) {
    double e = eps[i], r = (double)(direct(e) - 1.0L / ((long double)e * e));
    ok &= fabs(r + 1.0 / 12) < e * e / 100;            /* next term e^2/240 */
    ok &= fabs(closed(e) - 1 / (e * e) - r) < 1e-6;
  }
  /* zeta(-1) = eta(-1) / (1 - 2^2), eta(-1) = Abel sum = 1/4 */
  ok &= fabs(abel(0.999999) / (1 - 4) + 1.0 / 12) < 1e-9;
  for (d = 1; d <= 1000; d++)
    if (fabs(a_of(d) - 1) < 1e-12) found = found ? -1 : d;
  ok &= found == 26 && ghost_c(2) == -26 && 26 + ghost_c(2) == 0 && 26 - 1 == 25;
  return !ok;
}

int main(int argc, char **argv)
{
  static const double eps[] = { 1, 0.5, 0.2, 0.1, 0.05, 0.02, 0.01, 0.001 };
  int d = 26, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 2 || v > 1000) {
      fputs("usage: fact19 [-c] [D]   (D dimensions, 2 to 1000)\n", stderr);
      return 2;
    }
    d = v;
  }

  printf("fact 19: bosonic string theory works only in 26 spacetime dimensions,\n"
         "         25 of space and 1 of time\n\n");
  printf("(source: en.wikipedia.org/wiki/Bosonic_string_theory - the conformal\n"
         " (Weyl) anomaly cancels only in the critical dimension 26)\n\n");

  printf("1. the zero-point energy of the %d - 2 = %d transverse oscillators is\n"
         "   (D-2)/2 x (1 + 2 + 3 + ...) = %d/2 x (1 + 2 + 3 + ...)\n\n", d, d - 2, d - 2);

  printf("2. 1 + 2 + 3 + ... regularized: sum n e^(-n eps) = 1/eps^2 - 1/12 + O(eps^2)\n\n");
  printf("        eps     sum n e^(-n eps)          1/eps^2     difference\n");
  for (i = 0; i < 8; i++) {
    long double s = direct(eps[i]), inv = 1.0L / ((long double)eps[i] * eps[i]);
    printf("   %8g %20.10Lf %16.4Lf   %+.9Lf\n", eps[i], s, inv, s - inv);
  }
  printf("   %8s %20s %16s   %+.9f  = -1/12 = zeta(-1)\n\n", "-> 0", "", "", -1.0 / 12);
  printf("   (also: 1 - 2 + 3 - 4 + ... = 1/4 as an Abel sum, x/(1+x)^2 = %.9f at\n"
         "   x = 0.999999, and zeta(-1) = 1/4 / (1 - 2^2) = %.9f)\n\n",
         abel(0.999999), abel(0.999999) / -3);

  printf("3. so the vacuum energy is (D-2)/2 x (-1/12) = -(D-2)/24 = -a;\n"
         "   the first excited open string is a vector with only D-2 components,\n"
         "   so Lorentz invariance needs it massless: M^2 = (1 - a)/alpha' = 0, a = 1\n\n");
  printf("    D   a = (D-2)/24    1 - a\n");
  for (i = 2; i <= 30; i++)
    printf("   %2d   %12.6f %8.4f%s\n", i, a_of(i), 1 - a_of(i),
           i == 26 ? "   <- a = 1: 26 = 25 space + 1 time" : "");
  if (d > 30 || d < 2)
    printf("   %2d   %12.6f %8.4f\n", d, a_of(d), 1 - a_of(d));
  printf("\n   with D = %d, a = %d/24 = %.6f: %s\n\n", d, d - 2, a_of(d),
         d == 26 ? "a = 1, the first excited state is massless" :
         "a is not 1, so the theory is not Lorentz invariant");

  printf("4. the same as central charges: %d free bosons give c = %d, the ghosts\n"
         "   b, c (weights 2 and -1) give c = -2(6 x 2^2 - 6 x 2 + 1) = %d,\n"
         "   total %d + (%d) = %d: %s\n", d, d, ghost_c(2), d, ghost_c(2), d + ghost_c(2),
         d + ghost_c(2) ? "the conformal anomaly does not cancel"
                        : "the conformal anomaly cancels, only at D = 26");
  return 0;
}
