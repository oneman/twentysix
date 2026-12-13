/* fact46.c - fact 46 of doc/facts.txt, as text.
 *
 *   In 3D, turning in steps of 45 degrees reaches 26 directions: 8
 *   headings, 45 degrees apart, at each of 3 tilts (-45, 0 and +45
 *   degrees), plus straight up and straight down: 8 x 3 + 2 = 26.
 *
 * With steps of s degrees (s dividing 90) there are 360/s headings and
 * 180/s - 1 tilts between the poles, so (360/s)(180/s - 1) + 2
 * directions: 6 for 90 degrees (the faces of a cube), 26 for 45, 62 for
 * 30. Every direction is 45 degrees from the next one round its tilt
 * (at tilt 0) or up or down its heading. These are the same 26 as the
 * neighbours of a cube in a grid (fact 15), with the 8 corner
 * directions raised from 35.26 to 45 degrees of tilt.
 *
 *   ./fact46        show it: the 26 directions with heading, tilt and a
 *                   unit vector, and the count for other steps
 *   ./fact46 N      the directions for steps of N degrees (N divides 90)
 *   ./fact46 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846

static int count(int s) { return 360 / s * (180 / s - 1) + 2; }

/* unit vector for heading h and tilt t, degrees */
static void vec(double h, double t, double *v)
{
  double a = h * PI / 180, b = t * PI / 180;
  v[0] = cos(b) * cos(a); v[1] = cos(b) * sin(a); v[2] = sin(b);
}

static double angle(const double *a, const double *b)
{
  double d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  if (d > 1) d = 1;
  if (d < -1) d = -1;
  return acos(d) * 180 / PI;
}

static int check(void)
{
  double v[26][3], up[3] = { 0, 0, 1 }, w[3];
  int n = 0, h, t, i, j, ok = 1;
  for (t = -45; t <= 45; t += 45)
    for (h = 0; h < 360; h += 45) vec(h, t, v[n++]);
  vec(0, 90, v[n++]); vec(0, -90, v[n++]);
  ok = n == 26 && count(45) == 26 && count(90) == 6 && count(30) == 62;
  for (i = 0; i < 26; i++)              /* all different */
    for (j = i + 1; j < 26; j++) ok = ok && angle(v[i], v[j]) > 1;
  for (h = 0; h < 360; h += 45) {        /* 45 degree steps */
    double a[3], b[3];
    vec(h, 0, a); vec(h + 45, 0, b); ok = ok && fabs(angle(a, b) - 45) < 1e-9;
    vec(h, 45, b); ok = ok && fabs(angle(a, b) - 45) < 1e-9;
    ok = ok && fabs(angle(b, up) - 45) < 1e-9;
  }
  /* the grid's corner direction is tilted 35.26 degrees */
  w[0] = w[1] = w[2] = 1 / sqrt(3);
  vec(45, 0, v[0]);
  ok = ok && fabs(90 - angle(w, up) - 35.264) < 0.001;
  return !ok;
}

int main(int argc, char **argv)
{
  int s = 45, h, t, k = 0;
  double v[3];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    s = atoi(argv[1]);
    if (s < 1 || s > 90 || 90 % s) {
      fprintf(stderr, "usage: fact46 [-c] [N]   (N degrees, dividing 90)\n");
      return 2;
    }
  }
  if (s == 45) printf("fact 46: in 3D, turning in 45 degree steps reaches 26 directions:\n"
                      "8 headings x 3 tilts (-45, 0, +45) + straight up + straight down\n\n");
  printf("%d headings x %d tilt%s + 2 = %d directions for steps of %d degrees\n\n",
         360 / s, 180 / s - 1, 180 / s - 1 == 1 ? "" : "s", count(s), s);
  if (count(s) <= 62) {
    printf("    heading   tilt        x       y       z\n");
    for (t = 90; t >= -90; t -= s)
      for (h = 0; h < (abs(t) == 90 ? 1 : 360); h += s) {
        vec(h, t, v);
        if (abs(t) == 90) printf("  %3d  %4s     %+3d   %6.3f  %6.3f  %6.3f\n", ++k,
                                 t > 0 ? "up" : "down", t, 0.0, 0.0, v[2]);
        else printf("  %3d  %4d     %+3d   %6.3f  %6.3f  %6.3f\n", ++k, h, t, v[0], v[1], v[2]);
      }
  }
  printf("\nother steps:");
  for (t = 1; t <= 90; t++) if (90 % t == 0 && t >= 10) printf("  %d: %d", t, count(t));
  printf("\n");
  if (s == 45)
    printf("\nthe 26 neighbours of a cube in a grid (fact 15) point the same ways, but\n"
           "for the 8 corners, which are tilted 35.26 degrees, not 45\n");
  return 0;
}
