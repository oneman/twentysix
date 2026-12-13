/* fact22.c - fact 22 of doc/facts.txt, as text.
 *
 *   Iron-56, with 26 protons and 30 neutrons, has the lowest mass per
 *   nucleon of any nuclide.
 *
 * Its binding energy is about 8.79 MeV per nucleon. Nickel-62 binds a
 * little more per nucleon, but more of its nucleons are neutrons, which
 * are heavier than protons (or hydrogen atoms), so per nucleon it still
 * weighs more. Massive stars fuse up to nickel-56, which decays through
 * cobalt-56 to iron-56.
 *
 * The curve is the semi-empirical mass formula (Bethe-Weizsaecker)
 *   B = aV A - aS A^(2/3) - aC Z(Z-1)/A^(1/3) - aA (A-2Z)^2/A +- aP/A^(1/2)
 * with a common least-squares fit aV 15.8, aS 18.3, aC 0.714, aA 23.2,
 * aP 12 MeV, at the most bound Z for each A; it peaks in the iron group.
 * Measured values are from https://en.wikipedia.org/wiki/Iron-56 and
 * https://en.wikipedia.org/wiki/Nickel-62 ; mass per nucleon is also
 * computed from them, M/A = (Z m(1H) + N m(n))/A - B/A, with the CODATA
 * masses of the hydrogen atom and the neutron.
 *
 *   ./fact22        show it: the formula's curve and peak, and the
 *                   measured table
 *   ./fact22 A      the formula's terms for mass number A (2 to 300)
 *   ./fact22 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AV 15.8
#define AS 18.3
#define AC 0.714
#define AA 23.2
#define AP 12.0
#define MH 938.78307      /* MeV, hydrogen atom (CODATA) */
#define MN 939.56542      /* MeV, neutron (CODATA) */

struct term { double vol, surf, coul, asym, pair, b; };

static struct term semf(int a, int z)
{
  struct term t;
  int n = a - z;
  t.vol = AV * a;
  t.surf = -AS * pow(a, 2.0 / 3);
  t.coul = -AC * z * (z - 1) / cbrt(a);
  t.asym = -AA * (double)(a - 2 * z) * (a - 2 * z) / a;
  t.pair = (z % 2 == 0 && n % 2 == 0) ? AP / sqrt(a) : (z % 2 && n % 2) ? -AP / sqrt(a) : 0;
  t.b = t.vol + t.surf + t.coul + t.asym + t.pair;
  return t;
}

/* the most bound Z for mass number a */
static int bestz(int a)
{
  int z, best = 1;
  for (z = 1; z < a; z++)
    if (semf(a, z).b > semf(a, best).b) best = z;
  return best;
}

/* measured: B/A in MeV, and M/A in MeV/c^2 where the source gives it */
static const struct { const char *name; int z, a; double ba, ma; const char *src; } M[] = {
  { "Fe-56", 26, 56, 8.7903, 930.412, "Nickel-62 page (Iron-56 page: 8.79)" },
  { "Fe-58", 26, 58, 8.7922, 0, "Nickel-62 page" },
  { "Ni-60", 28, 60, 0, 930.420, "Nickel-62 page" },
  { "Ni-62", 28, 62, 8.7945, 930.417, "Nickel-62 page" },
};
#define NM 4

static double mass_per(int z, int a, double ba) { return (z * MH + (a - z) * MN) / a - ba; }
static double ba_from(int z, int a, double ma) { return (z * MH + (a - z) * MN) / a - ma; }

static void peak(int *pa, int *pz)
{
  int a;
  double best = 0;
  for (a = 2; a <= 300; a++) {
    int z = bestz(a);
    double v = semf(a, z).b / a;
    if (v > best) { best = v; *pa = a; *pz = z; }
  }
}

static int check(void)
{
  int pa = 0, pz = 0, ok = 1;
  double fe = mass_per(26, 56, 8.7903), ni = mass_per(28, 62, 8.7945),
         fe58 = mass_per(26, 58, 8.7922), ni60 = 930.420;
  peak(&pa, &pz);
  ok &= pa >= 50 && pa <= 66 && pz >= 24 && pz <= 30;           /* iron group */
  ok &= fe < ni && fe < fe58 && fe < ni60;                       /* lowest M/A */
  ok &= 8.7945 > 8.7922 && 8.7945 > 8.7903;                      /* highest B/A */
  /* a second way: the computed M/A agree with the source's to 1 keV,
   * and the Iron-56 page's total binding energy 492253.892 keV / 56 */
  ok &= fabs(fe - 930.412) < 0.001 && fabs(ni - 930.417) < 0.001;
  ok &= fabs(492253.892 / 56 / 1000 - 8.7903) < 0.0001;
  ok &= M[0].z == 26 && M[0].a - M[0].z == 30;
  return !ok;
}

int main(int argc, char **argv)
{
  int pa = 0, pz = 0, a, i;
  char bar[80];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    struct term t;
    if (*end || end == argv[1] || v < 2 || v > 300) {
      fputs("usage: fact22 [-c] [A]   (A from 2 to 300)\n", stderr);
      return 2;
    }
    a = v;
    i = bestz(a);
    t = semf(a, i);
    printf("A = %d: the formula binds it most with Z = %d, N = %d\n\n", a, i, a - i);
    printf("  volume      %+10.2f MeV   15.8 A\n", t.vol);
    printf("  surface     %+10.2f MeV   -18.3 A^(2/3)\n", t.surf);
    printf("  Coulomb     %+10.2f MeV   -0.714 Z(Z-1)/A^(1/3)\n", t.coul);
    printf("  asymmetry   %+10.2f MeV   -23.2 (A-2Z)^2/A\n", t.asym);
    printf("  pairing     %+10.2f MeV   +-12/A^(1/2)\n", t.pair);
    printf("  total B     %+10.2f MeV,  B/A = %.4f MeV\n", t.b, t.b / a);
    return 0;
  }

  printf("fact 22: iron-56, with 26 protons and 30 neutrons, has the lowest mass\n"
         "         per nucleon of any nuclide\n\n");
  printf("binding energy per nucleon from the semi-empirical mass formula, at the\n"
         "most bound Z for each mass number A:\n\n");
  printf("    A   Z    B/A MeV\n");
  for (a = 4; a <= 240; a += a < 40 ? 4 : a < 80 ? 2 : 20) {
    int z = bestz(a), k;
    double v = semf(a, z).b / a;
    k = v > 5 ? (int)((v - 5) * 12 + 0.5) : 0;
    memset(bar, '#', k); bar[k] = 0;
    printf("  %3d  %2d  %8.4f %s%s\n", a, z, v, bar,
           a == 56 ? "  <- iron-56" : a == 62 ? "  <- nickel-62" : "");
  }
  peak(&pa, &pz);
  printf("\n(bars from 5 MeV) the formula peaks at A = %d, Z = %d: %.4f MeV per nucleon,\n"
         "in the iron group\n\n", pa, pz, semf(pa, pz).b / pa);

  printf("measured (Wikipedia, Iron-56 and Nickel-62 pages); M/A computed as\n"
         "(Z x %.5f + N x %.5f)/A - B/A MeV, \"*\" = derived the other way:\n\n", MH, MN);
  printf("  nuclide   Z   N   B/A MeV    M/A MeV/c^2   source M/A\n");
  for (i = 0; i < NM; i++) {
    double ba = M[i].ba ? M[i].ba : ba_from(M[i].z, M[i].a, M[i].ma);
    double ma = mass_per(M[i].z, M[i].a, ba);
    char s[20] = "-";
    if (M[i].ma) snprintf(s, sizeof s, "%.3f", M[i].ma);
    printf("  %-7s  %2d  %2d   %7.4f%s   %10.4f    %s%s\n", M[i].name, M[i].z, M[i].a - M[i].z,
           ba, M[i].ba ? " " : "*", ma, s,
           i == 0 ? "   <- lowest mass per nucleon" : i == 3 ? "   <- highest B/A" : "");
  }
  printf("\nnickel-62 binds %.4f MeV more per nucleon than iron-56, but its share of\n"
         "neutrons is %d/62 = %.4f against %d/56 = %.4f, and each neutron outweighs a\n"
         "hydrogen atom by %.4f MeV: %.4f MeV more per nucleon, so iron-56 is lighter\n",
         8.7945 - 8.7903, 34, 34 / 62.0, 30, 30 / 56.0, MN - MH, (34 / 62.0 - 30 / 56.0) * (MN - MH));
  printf("\nmassive stars fuse up to nickel-56, which decays to cobalt-56 and then to\n"
         "iron-56 (source: Wikipedia, Iron-56)\n");
  return 0;
}
