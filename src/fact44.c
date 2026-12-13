/* fact44.c - fact 44 of doc/facts.txt, as text.
 *
 *   Earth-Mars launch windows come round about every 26 months.
 *
 * Earth goes round the Sun in 365.256 days and Mars in 686.980, so
 * Earth gains a lap on Mars every 1 / (1/365.256 - 1/686.980) = 779.9
 * days, 25.6 months: the synodic period. A spacecraft on the cheapest
 * path, half an ellipse touching both orbits (Hohmann), flies 259 days
 * and must leave when Mars is 44 degrees ahead of Earth, which happens
 * once a synodic period, about 3 months before Mars is opposite the
 * Sun. With circular orbits as here the dates drift a few weeks from the
 * real ones, as Mars's orbit is eccentric (source: Wikipedia, Launch
 * window).
 *
 *   ./fact44        show it: the synodic period, the transfer, and the
 *                   windows and oppositions from 2024 to 2040
 *   ./fact44 N      the windows up to the year N (2025 to 3000)
 *   ./fact44 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EARTH 365.256363      /* sidereal year, days */
#define MARS 686.980          /* days */
#define AMARS 1.523679        /* Mars's orbit, AU */
#define OPP 2460692.0         /* Julian day of the opposition of 16 January 2025 */

static double synodic(void) { return 1 / (1 / EARTH - 1 / MARS); }
static double flight(void) { return EARTH * pow((1 + AMARS) / 2, 1.5) / 2; }
static double lead(void) { return 180 - 360 * flight() / MARS; }   /* degrees */

/* Julian day number to calendar date */
static void date(double jd, int *y, int *m, int *d)
{
  long z = (long)(jd + 0.5), a, b, c, dd, e, alpha;
  alpha = (long)((z - 1867216.25) / 36524.25);
  a = z + 1 + alpha - alpha / 4;
  b = a + 1524;
  c = (long)((b - 122.1) / 365.25);
  dd = (long)(365.25 * c);
  e = (long)((b - dd) / 30.6001);
  *d = (int)(b - dd - (long)(30.6001 * e));
  *m = (int)(e < 14 ? e - 1 : e - 13);
  *y = (int)(*m > 2 ? c - 4716 : c - 4715);
}

static int check(void)
{
  double s = synodic(), months = s / (365.2425 / 12);
  int y, m, d;
  date(OPP, &y, &m, &d);
  return !(fabs(s - 779.94) < 0.05 && months > 25.5 && months < 26 && fabs(flight() - 259) < 1 &&
           fabs(lead() - 44.3) < 0.2 && y == 2025 && m == 1 && d == 16);
}

int main(int argc, char **argv)
{
  static const char *mon[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep",
                               "Oct", "Nov", "Dec" };
  int last = 2040, y, m, d, k;
  double s = synodic(), before = lead() / 360 * s;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    last = atoi(argv[1]);
    if (last < 2025 || last > 3000) {
      fprintf(stderr, "usage: fact44 [-c] [N]   (the year N, 2025 to 3000)\n");
      return 2;
    }
  }
  printf("fact 44: Earth-Mars launch windows come round about every 26 months\n\n");
  printf("  synodic period = 1 / (1/%.3f - 1/%.3f) = %.1f days = %.2f months\n",
         EARTH, MARS, s, s / (365.2425 / 12));
  printf("  Hohmann transfer: half an ellipse with semi-major axis %.3f AU, %.0f days of flight\n",
         (1 + AMARS) / 2, flight());
  printf("  leave when Mars is 180 - 360 x %.0f / %.0f = %.1f degrees ahead of Earth,\n"
         "  %.0f days before Mars is opposite the Sun\n\n", flight(), MARS, lead(), before);
  printf("  window        opposition    (circular orbits; real dates differ by weeks)\n");
  for (k = 0;; k++) {
    double opp = OPP + k * s;
    int y2, m2, d2;
    date(opp - before, &y, &m, &d);
    if (y > last) break;
    date(opp, &y2, &m2, &d2);
    printf("  %s %2d %d   %s %2d %d\n", mon[m - 1], d, y, mon[m2 - 1], d2, y2);
  }
  return 0;
}
