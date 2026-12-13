/* fact23.c - fact 23 of doc/facts.txt, as text.
 *
 *   Aluminium-26 is radioactive, with a half-life of about 717,000 years,
 *   and decays to stable magnesium-26.
 *
 * It decays by positron emission or electron capture (4.004 MeV); the
 * 1809 keV gamma ray from its decay, seen by the HEAO-3 satellite in
 * 1984, was the first gamma emission observed from the Galactic Centre,
 * and its heat could melt and differentiate early planetesimals, as it
 * did in the asteroids Ceres and Vesta.
 *
 * Source: https://en.wikipedia.org/wiki/Aluminium-26 . The rest is the
 * decay law: lambda = ln 2 / T, mean life 1/lambda, N(t) = N0 e^(-lambda t)
 * = N0 2^(-t/T), and every atom lost is a magnesium-26 atom gained.
 *
 *   ./fact23        show it: the decay constant, the mean life, and what
 *                   is left after whole half-lives and after 1, 5, 10 Myr
 *   ./fact23 N      what is left after N years (0 to 10^11)
 *   ./fact23 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HALF 717000.0                  /* years */
#define YEAR (365.25 * 86400)          /* seconds, a Julian year */

static double lambda(void) { return log(2) / HALF; }
static double left(double t) { return exp(-lambda() * t); }

static void row(double t, const char *note)
{
  double f = left(t);
  printf("  %14.0f  %8.4f  %14.6e  %14.6e%s%s\n", t, t / HALF, f, 1 - f, *note ? "   " : "",
         note);
}

static int check(void)
{
  int k, ok = 1;
  double f = 1, s = 0, dt = 1000, t;
  /* a second way: halve k times against e^(-lambda k T) */
  for (k = 1; k <= 20; k++) {
    f /= 2;
    ok &= fabs(left(k * HALF) / f - 1) < 1e-9;
  }
  /* the mean life by summing t lambda e^(-lambda t) dt numerically */
  for (t = dt / 2; t < 40 * HALF; t += dt) s += t * lambda() * left(t) * dt;
  ok &= fabs(s * lambda() - 1) < 1e-4;
  ok &= fabs(left(HALF) - 0.5) < 1e-12 && fabs(left(HALF) + (1 - left(HALF)) - 1) < 1e-15;
  ok &= fabs(left(1e6) - pow(2, -1e6 / HALF)) < 1e-12;
  return !ok;
}

int main(int argc, char **argv)
{
  static const double myr[] = { 1e6, 5e6, 10e6 };
  int k;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    double t = strtod(argv[1], &end);
    if (*end || end == argv[1] || !(t >= 0 && t <= 1e11)) {
      fputs("usage: fact23 [-c] [N]   (N years, 0 to 10^11)\n", stderr);
      return 2;
    }
    printf("after %.0f years (%.4f half-lives of aluminium-26):\n\n", t, t / HALF);
    printf("  aluminium-26 left       %.6e  (%.4f%%)\n", left(t), 100 * left(t));
    printf("  turned to magnesium-26  %.6e  (%.4f%%)\n", 1 - left(t), 100 * (1 - left(t)));
    return 0;
  }

  printf("fact 23: aluminium-26 is radioactive, with a half-life of about 717,000\n"
         "         years, and decays to stable magnesium-26\n\n");
  printf("  13 protons + 13 neutrons = 26 nucleons; it decays by positron emission\n"
         "  or electron capture (4.004 MeV) to magnesium-26, 12 protons + 14 neutrons\n\n");
  printf("  half-life T        %.0f years\n", HALF);
  printf("  decay constant     ln 2 / T = %.6e per year = %.6e per second\n",
         lambda(), lambda() / YEAR);
  printf("  mean life          1 / lambda = T / ln 2 = %.0f years\n\n", 1 / lambda());

  printf("           years  half-lives    Al-26 left    Mg-26 made\n");
  for (k = 0; k <= 8; k++) row(k * HALF, k ? "" : "start");
  for (k = 0; k < 3; k++) {
    char note[40];
    snprintf(note, sizeof note, "%.0f Myr", myr[k] / 1e6);
    row(myr[k], note);
  }
  row(1 / lambda(), "one mean life: 1/e left");

  printf("\nits 1809 keV gamma line, seen by HEAO-3 in 1984, was the first gamma\n"
         "emission observed from the Galactic Centre; its heat could melt early\n"
         "planetesimals, as in the asteroids Ceres and Vesta\n");
  printf("(source: en.wikipedia.org/wiki/Aluminium-26)\n");
  return 0;
}
