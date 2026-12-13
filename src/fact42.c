/* fact42.c - fact 42 of doc/facts.txt, as text.
 *
 *   Iron (Z = 26) shines an X-ray line at about 6.4 keV, and in the disk
 *   around a black hole the line is smeared out to lower energies in a
 *   way that measures how fast the black hole spins.
 *
 * An X-ray knocks out an iron atom's innermost electron and one from
 * the next shell drops into the hole: the K-alpha line. Moseley's law
 * puts it at 13.6 eV x (Z - 1)^2 x (1 - 1/4) = 10.2 eV x 25^2 = 6.375
 * keV for Z = 26; it is measured at 6.40 keV. Gas in a disk orbiting a
 * black hole is red-shifted by gravity and by its own speed, most at the
 * disk's inner edge, the innermost stable circular orbit (ISCO). For a
 * black hole of spin a (0 to nearly 1) the ISCO is at r = 6 down to 1.24
 * gravitational radii (Bardeen, Press and Teukolsky 1972), and a disk
 * seen face on sends the line from there at 6.4 x g keV, with
 *
 *     g = sqrt(1 - 3/r + 2a r^(-3/2)) / (1 + a r^(-3/2)).
 *
 * The lower the line's red wing reaches, the faster the spin (source:
 * Fabian et al., "Broad iron lines in active galactic nuclei", NED).
 *
 *   ./fact42        show it: Moseley's law for elements near iron, and
 *                   the ISCO and lowest line energy for spins 0 to 0.998
 *   ./fact42 N      the same with the spin table at a = N / 1000
 *   ./fact42 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE 6.40      /* keV, measured iron K-alpha */

static double moseley(int z) { return 13.6e-3 * (z - 1) * (z - 1) * 0.75; }   /* keV */

static double isco(double a)
{
  double z1 = 1 + cbrt(1 - a * a) * (cbrt(1 + a) + cbrt(1 - a));
  double z2 = sqrt(3 * a * a + z1 * z1);
  return 3 + z2 - sqrt((3 - z1) * (3 + z1 + 2 * z2));
}

static double gfac(double r, double a)
{
  double q = pow(r, -1.5);
  return sqrt(1 - 3 / r + 2 * a * q) / (1 + a * q);
}

static int check(void)
{
  return !(fabs(moseley(26) - 6.375) < 1e-9 && fabs(moseley(26) - LINE) < 0.05 &&
           fabs(isco(0) - 6) < 1e-9 && fabs(isco(0.998) - 1.237) < 0.001 &&
           fabs(gfac(6, 0) - sqrt(0.5)) < 1e-12 && fabs(isco(1) - 1) < 1e-6 &&
           gfac(isco(0.998), 0.998) < gfac(isco(0.5), 0.5));
}

int main(int argc, char **argv)
{
  static const char *name[] = { "Cr", "Mn", "Fe", "Co", "Ni" };
  static const double spins[] = { 0, 0.25, 0.5, 0.7, 0.9, 0.95, 0.99, 0.998 };
  double extra = -1;
  int z, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    long k = atol(argv[1]);
    if (k < 0 || k > 999) {
      fprintf(stderr, "usage: fact42 [-c] [N]   (spin N/1000, N from 0 to 999)\n");
      return 2;
    }
    extra = k / 1000.0;
  }
  printf("fact 42: iron, element 26, shines an X-ray line at about 6.4 keV, and its\n"
         "smeared shape near a black hole measures the black hole's spin\n\n");
  printf("Moseley's law, K-alpha = 10.2 eV x (Z - 1)^2:\n\n");
  for (z = 24; z <= 28; z++)
    printf("  %s  Z = %d   10.2 x %2d^2 = %.3f keV%s\n", name[z - 24], z, z - 1, moseley(z),
           z == 26 ? "   <- iron, measured 6.40" : "");
  printf("\nthe disk's inner edge and how far down the line is shifted there (face on):\n\n");
  printf("   spin a    ISCO (GM/c^2)      g     line from the edge\n");
  for (i = 0; i < 9; i++) {
    double a = i < 8 ? spins[i] : extra, r, g;
    if (i == 8 && extra < 0) break;
    r = isco(a); g = gfac(r, a);
    printf("  %7.3f   %13.3f   %6.3f   %6.2f keV%s\n", a, r, g, LINE * g, i == 8 ? "   <- yours" : "");
  }
  printf("\nnot spinning, the line reaches down to %.2f keV; near the top spin, to %.2f keV\n",
         LINE * gfac(6, 0), LINE * gfac(isco(0.998), 0.998));
  return 0;
}
