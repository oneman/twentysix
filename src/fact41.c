/* fact41.c - fact 41 of doc/facts.txt, as text.
 *
 *   Magnesium-26 is 11.0% of natural magnesium, and the extra
 *   magnesium-26 left by decayed aluminium-26 dates the early solar
 *   system.
 *
 * Natural magnesium is 79.0% Mg-24, 10.0% Mg-25 and 11.0% Mg-26
 * (source: Wikipedia, Isotopes of magnesium). Aluminium-26 decays to
 * Mg-26 with a half-life of 717,000 years and is long gone, but a
 * mineral that formed while it lived, rich in aluminium (Al-27) and poor
 * in magnesium, now holds extra Mg-26 in proportion to its Al/Mg. Plot
 * Mg-26/Mg-24 against Al-27/Mg-24 for several minerals of one rock and
 * they fall on a line, an isochron, whose slope is the Al-26/Al-27 the
 * rock started with. The oldest solids have about 5 x 10^-5 (source:
 * Wikipedia, Aluminium-26), and each half-life later the slope halves:
 * a slope one tenth as steep means 717,000 x log2 10 = 2.38 million
 * years later.
 *
 *   ./fact41        show it: the isotopes, and the isochron of a rock
 *                   formed 1 million years after the first solids
 *   ./fact41 N      the same for a rock formed N thousand years later
 *                   (0 to 10000)
 *   ./fact41 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HALF 717000.0          /* years, aluminium-26 */
#define START 5e-5             /* Al-26/Al-27 in the first solids */

static const double MG[3] = { 0.790, 0.100, 0.110 };   /* Mg-24, 25, 26 */

static double slope(double years) { return START * pow(0.5, years / HALF); }
static double age(double s) { return HALF * log(START / s) / log(2); }

static int check(void)
{
  double base = MG[2] / MG[0];
  return !(fabs(MG[0] + MG[1] + MG[2] - 1) < 1e-9 && fabs(MG[2] - 0.110) < 1e-9 &&
           fabs(age(slope(1e6)) - 1e6) < 1 && fabs(age(START / 10) - 2.3818e6) < 1e3 &&
           fabs(base - 0.13924) < 1e-4);
}

int main(int argc, char **argv)
{
  double years = 1e6, s, base = MG[2] / MG[0], r;
  int i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    long k = atol(argv[1]);
    if (k < 0 || k > 10000) {
      fprintf(stderr, "usage: fact41 [-c] [N]   (N thousand years, 0 to 10000)\n");
      return 2;
    }
    years = k * 1000.0;
  }
  printf("fact 41: magnesium-26 is 11.0%% of natural magnesium, and its excess from\n"
         "aluminium-26 dates the early solar system\n\n");
  printf("natural magnesium:\n\n");
  for (i = 0; i < 3; i++) {
    int bar = (int)(MG[i] * 50 + 0.5), j;
    printf("  Mg-%d  %5.1f%%  ", 24 + i, MG[i] * 100);
    for (j = 0; j < bar; j++) putchar(i == 2 ? '#' : '=');
    putchar('\n');
  }
  s = slope(years);
  printf("\nso Mg-26/Mg-24 = 11.0 / 79.0 = %.4f where no aluminium-26 has decayed\n\n", base);
  printf("a rock formed %.0f years after the first solids started with\n"
         "Al-26/Al-27 = 5e-5 x 2^-(%.0f / 717000) = %.3g; its minerals now read:\n\n",
         years, years, s);
  printf("  Al-27/Mg-24   Mg-26/Mg-24   excess, parts per 10,000\n");
  for (r = 0; r <= 100; r += 20)
    printf("  %11.0f   %11.6f   %8.2f\n", r, base + s * r, s * r * 1e4 / base);
  printf("\nthe line's slope, %.3g, gives back the age: 717000 x log2(5e-5 / %.3g) = %.0f years\n",
         s, s, age(s));
  return 0;
}
