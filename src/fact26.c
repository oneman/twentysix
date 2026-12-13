/* fact26.c - fact 26 of doc/facts.txt, as text.
 *
 *   John Baez counts 26 fundamental dimensionless constants in the
 *   Standard Model and cosmology.
 *
 * His list (source: https://math.ucr.edu/home/baez/constants.html):
 * the masses of the 6 quarks and the 6 leptons (3 of them neutrinos),
 * 4 numbers for the Cabibbo-Kobayashi-Maskawa (CKM) matrix that mixes
 * the quarks, 4 for the Pontecorvo-Maki-Nakagawa-Sakata (PMNS) matrix
 * that mixes the neutrinos, 2 for the Higgs (its mass and the
 * expectation value of its field), 3 coupling constants for the forces
 * (U(1), SU(2) and the strong force) and the cosmological constant.
 * The masses become pure numbers when divided by the Planck mass. He
 * calls 26 his best guess, and other authors count differently.
 *
 *   ./fact26        show it: the constants by group, and the sum
 *   ./fact26 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <string.h>

static const struct group { const char *name; int count; const char *items[6]; } groups[] = {
  { "quark masses", 6, { "up", "down", "charmed", "strange", "top", "bottom" } },
  { "lepton masses", 6, { "electron", "electron neutrino", "muon", "mu neutrino", "tau",
                          "tau neutrino" } },
  { "numbers for the CKM matrix (quark mixing)", 4, { 0 } },
  { "numbers for the PMNS matrix (neutrino mixing)", 4, { 0 } },
  { "Higgs parameters", 2, { "mass of the Higgs boson", "expectation value of the Higgs field" } },
  { "gauge coupling constants", 3, { "U(1)", "SU(2)", "strong" } },
  { "cosmological constant", 1, { "the cosmological constant" } },
};
#define NG (int)(sizeof groups / sizeof *groups)

static int check(void)
{
  static const int stated[NG] = { 6, 6, 4, 4, 2, 3, 1 };
  int g, k, sum = 0, named = 0, unnamed = 0;
  for (g = 0; g < NG; g++) {
    int here = 0;
    for (k = 0; k < 6 && groups[g].items[k]; k++) here++;
    if (here) named += here; else unnamed += groups[g].count;
    if (here && here != groups[g].count) return 1;   /* every name is counted */
    if (groups[g].count != stated[g]) return 1;
    sum += groups[g].count;
  }
  return !(sum == 26 && named + unnamed == 26 && named == 18 && unnamed == 8);
}

int main(int argc, char **argv)
{
  int g, k, sum = 0, num = 0;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    fputs("usage: fact26 [-c]\n", stderr);
    return 2;
  }

  printf("fact 26: John Baez counts 26 fundamental dimensionless constants\n\n"
         "(source: https://math.ucr.edu/home/baez/constants.html; other authors\n"
         "count differently, so this is his tally)\n");
  for (g = 0; g < NG; g++) {
    printf("\n%d %s\n", groups[g].count, groups[g].name);
    for (k = 0; k < groups[g].count; k++) {
      num++;
      if (groups[g].items[k])
        printf("  %2d  %s\n", num, groups[g].items[k]);
      else
        printf("  %2d  number %d of %d\n", num, k + 1, groups[g].count);
    }
  }
  printf("\n");
  for (g = 0; g < NG; g++) {
    sum += groups[g].count;
    printf("%d %s ", groups[g].count, g + 1 < NG ? "+" : "=");
  }
  printf("%d\n", sum);
  printf("\nthe masses become pure numbers when divided by the Planck mass; Baez\n"
         "calls 26 his best guess, and there are different ways to count\n");
  return 0;
}
