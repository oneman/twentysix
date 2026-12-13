/* fact43.c - fact 43 of doc/facts.txt, as text.
 *
 *   The Sun is about 26,700 light-years from the black hole at the
 *   centre of the Milky Way.
 *
 * The GRAVITY instrument timed the star S2 round the black hole Sgr A*
 * and measured the distance as R0 = 8178 parsecs, give or take 13
 * (statistical) and 22 (systematic) (source: GRAVITY Collaboration 2019,
 * https://arxiv.org/abs/1904.05721). A parsec is the distance at which
 * 1 astronomical unit looks 1 arcsecond wide, 648000/pi AU, and a
 * light-year is the distance light goes in a Julian year of 365.25 days,
 * so 1 parsec = 3.2616 light-years and 8178 parsecs = 26,673 light-years:
 * the light we see from there left 26,673 years ago.
 *
 *   ./fact43        show it: the units worked out from their definitions
 *   ./fact43 N      the same for a distance of N parsecs (1 to 10^9)
 *   ./fact43 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AU 149597870700.0                    /* metres, exactly */
#define C 299792458.0                        /* metres a second, exactly */
#define YEAR (365.25 * 86400)                /* Julian year, seconds */
#define PI 3.14159265358979323846

static double parsec(void) { return AU * 648000 / PI; }
static double lightyear(void) { return C * YEAR; }

static int check(void)
{
  double ly = 8178 * parsec() / lightyear();
  return !(fabs(parsec() / lightyear() - 3.26156) < 1e-5 && ly > 26000 && ly < 27000 &&
           fabs(ly - 26673) < 1 && (8178 - 35) * parsec() / lightyear() > 26500);
}

int main(int argc, char **argv)
{
  double pc = 8178, ly;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    pc = atof(argv[1]);
    if (pc < 1 || pc > 1e9) {
      fprintf(stderr, "usage: fact43 [-c] [N]   (N parsecs, 1 to 10^9)\n");
      return 2;
    }
  }
  ly = pc * parsec() / lightyear();
  if (pc == 8178)
    printf("fact 43: the Sun is about 26,700 light-years from the black hole at the\n"
           "centre of the Milky Way (8178 parsecs, GRAVITY 2019)\n\n");
  printf("  1 AU          = %.0f m\n", AU);
  printf("  1 parsec      = 648000 / pi AU = %.6g m\n", parsec());
  printf("  1 light-year  = 299792458 m/s x 365.25 x 86400 s = %.6g m\n", lightyear());
  printf("  1 parsec      = %.5f light-years\n\n", parsec() / lightyear());
  printf("  %.0f parsecs = %.0f x %.5f = %.0f light-years = %.3g km\n", pc, pc,
         parsec() / lightyear(), ly, pc * parsec() / 1000);
  if (pc == 8178)
    printf("\ntaking both stated errors together, 13 + 22 = 35 parsecs either way, it is %.0f to %.0f\n"
           "light-years; light from there left about 26,700 years ago\n",
           (pc - 35) * parsec() / lightyear(), (pc + 35) * parsec() / lightyear());
  return 0;
}
