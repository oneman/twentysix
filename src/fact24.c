/* fact24.c - fact 24 of doc/facts.txt, as text.
 *
 *   Earth's spin axis precesses with a cycle of about 26,000 years; the
 *   current rate gives 25,772 years.
 *
 * The axis keeps its tilt to the ecliptic (the obliquity, about 23.4
 * degrees) but turns around the ecliptic pole, so the north celestial
 * pole draws a circle of that radius on the sky, opposite to the Earth's
 * daily turn. The rate is about 50.3 arcseconds a year (the IAU value is
 * 5028.796195 arcseconds per century), so a full turn of 360 x 3600
 * arcseconds takes 1296000 / 50.28796195 = 25,772 years.
 *
 * Source: https://en.wikipedia.org/wiki/Axial_precession (rate,
 * period, obliquity 23.43928 degrees at J2000, and the pole stars: Thuban
 * in 3000 BC, Kochab from 1500 BC to AD 500, Polaris now, Gamma Cephei in
 * about 3,200 years, Vega in about 11,000, Polaris again around 27,800).
 * The pole's place is computed from the steady rate; the real rate drifts
 * slowly, so the period is approximate.
 *
 *   ./fact24        show it: the period from the rate, and the pole's
 *                   place every 2,000 years round one cycle
 *   ./fact24 N      where the pole is N years from now (now = J2000;
 *                   -1000000 to 1000000)
 *   ./fact24 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE (5028.796195 / 100)        /* arcseconds per year (IAU) */
#define OBL 23.43928                    /* degrees, J2000 */
#define PI 3.14159265358979323846

static double period(double rate) { return 360.0 * 3600 / rate; }

/* degrees turned round the ecliptic pole after t years */
static double turn(double t) { return t * RATE / 3600; }

/* angular distance (degrees) between the pole now and after t years:
 * two points at colatitude OBL from the ecliptic pole, turn(t) apart */
static double dist(double t)
{
  double e = OBL * PI / 180, a = turn(t) * PI / 180;
  double c = cos(e) * cos(e) + sin(e) * sin(e) * cos(a);
  return acos(c > 1 ? 1 : c < -1 ? -1 : c) * 180 / PI;
}

static const struct { double year; const char *what; } STAR[] = {
  { -3000, "Thuban was the pole star (3000 BC)" },
  { -1500, "Kochab the pole star, from 1500 BC ..." },
  { 500, "... to AD 500" },
  { 2000, "Polaris, the pole star now" },  /* now: drawn with the row at 0 */
  { 5200, "Gamma Cephei, in about 3,200 years" },
  { 13000, "toward Vega, over the next 11,000 years" },
  { 27800, "Polaris again, around 27,800" },
};

static void where(double t)
{
  double a = fmod(turn(t), 360);
  if (a < 0) a += 360;
  printf("  %+9.0f  %8.2f  %6.4f  %8.2f", t, a, a / 360, dist(t));
}

static int check(void)
{
  int ok = 1;
  double p = period(RATE);
  ok &= p > 25771 && p < 25772 && (int)(p + 0.5) == 25772;    /* the source's 25,772 */
  ok &= p > 25000 && p < 27000;                                 /* about 26,000 */
  ok &= fabs(3600 / RATE - 71.6) < 0.05;                        /* 1 degree in 71.6 years */
  ok &= fabs(period(50.3) - 25765) < 1;                         /* the rounded rate */
  /* a second way: half a turn puts the pole 2 x obliquity away, a whole
   * turn brings it back */
  ok &= fabs(dist(p / 2) - 2 * OBL) < 1e-9 && dist(p) < 1e-5;
  return !ok;
}

int main(int argc, char **argv)
{
  double p = period(RATE);
  int i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    double t = strtod(argv[1], &end);
    if (*end || end == argv[1] || !(t >= -1e6 && t <= 1e6)) {
      fputs("usage: fact24 [-c] [N]   (N years from now, -1000000 to 1000000)\n", stderr);
      return 2;
    }
    printf("after %.0f years (now = J2000) the pole has turned %.2f degrees round the\n"
           "ecliptic pole, %.4f of a cycle of %.0f years\n\n", t, turn(t), turn(t) / 360, p);
    printf("      years      turn   cycle  from now\n");
    where(t);
    printf("  degrees\n\nit is %.2f degrees from where the pole is now (at most 2 x %.2f = %.2f)\n",
           dist(t), OBL, 2 * OBL);
    return 0;
  }

  printf("fact 24: Earth's spin axis precesses with a cycle of about 26,000 years;\n"
         "         the current rate gives 25,772 years\n\n");
  printf("  rate:        5028.796195 arcseconds per century (IAU) = %.6f a year\n", RATE);
  printf("               so 1 degree takes 3600 / %.4f = %.1f years\n", RATE, 3600 / RATE);
  printf("  period:      360 x 3600 / %.6f = %.2f years\n", RATE, p);
  printf("               (with the rounded 50.3 a year: %.0f years)\n", period(50.3));
  printf("  obliquity:   %.5f degrees, the radius of the pole's circle\n\n", OBL);

  printf("the north celestial pole round one cycle (turn = degrees round the ecliptic\n"
         "pole; from now = degrees from where the pole is now):\n\n");
  printf("      years      turn   cycle  from now   (years from J2000)\n");
  {   /* every 2,000 years, with the source's dates in their places */
    int k = 0, ns = (int)(sizeof STAR / sizeof STAR[0]);
    for (i = -6000; i <= 26000; i += 2000) {
      for (; k < ns && STAR[k].year - 2000 <= i; k++) {
        if (STAR[k].year - 2000 == i) continue;
        where(STAR[k].year - 2000);
        printf("   %s\n", STAR[k].what);
      }
      where(i);
      if (i == 0) printf("   %s", STAR[3].what);
      putchar('\n');
    }
    for (; k < ns; k++) {
      where(STAR[k].year - 2000);
      printf("   %s\n", STAR[k].what);
    }
  }
  printf("\npole stars and dates from the source; the circle's radius is the\n"
         "obliquity, %.2f degrees, so half a cycle on the pole is %.2f degrees away\n",
         OBL, 2 * OBL);
  printf("(source: en.wikipedia.org/wiki/Axial_precession)\n");
  return 0;
}
