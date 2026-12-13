/* fact21.c - fact 21 of doc/facts.txt, as text.
 *
 *   Iron is element 26, in group 8 and period 4, with electron
 *   configuration [Ar] 3d6 4s2.
 *
 * Electrons fill subshells in the order of the Madelung rule: lowest
 * n + l first, and for equal n + l the lowest n first, so 4s (4 + 0)
 * fills before 3d (3 + 2). 26 electrons fill 1s2 2s2 2p6 3s2 3p6 4s2 and
 * leave 6 for 3d: [Ar] 3d6 4s2. The period is the highest shell n, and a
 * d-block group is the d and s electrons past the noble gas, 6 + 2 = 8.
 * A few elements (Cr, Cu and some heavier ones) break the rule in their
 * measured ground state.
 *
 * Source for iron on Earth: Guinness World Records, "Most common element
 * of the Earth (by mass)": iron is 32.1% of the Earth's mass and the core
 * is 88.8% iron.
 *
 *   ./fact21        show it for iron: the filling order, the
 *                   configuration, its short form, period and group
 *   ./fact21 Z      the same for element Z (1 to 118)
 *   ./fact21 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NSUB 19

static const char *SYM[119] = { "",
  "H", "He", "Li", "Be", "B", "C", "N", "O", "F", "Ne", "Na", "Mg", "Al", "Si",
  "P", "S", "Cl", "Ar", "K", "Ca", "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni",
  "Cu", "Zn", "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y", "Zr", "Nb",
  "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn", "Sb", "Te", "I", "Xe",
  "Cs", "Ba", "La", "Ce", "Pr", "Nd", "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho",
  "Er", "Tm", "Yb", "Lu", "Hf", "Ta", "W", "Re", "Os", "Ir", "Pt", "Au", "Hg",
  "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th", "Pa", "U", "Np",
  "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm", "Md", "No", "Lr", "Rf", "Db", "Sg",
  "Bh", "Hs", "Mt", "Ds", "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og" };

/* elements whose measured ground state is not the Madelung one */
static const int ODD[] = { 24, 29, 41, 42, 44, 45, 46, 47, 57, 58, 64, 78, 79,
                           89, 90, 91, 92, 93, 96, 103 };

static const char L[] = "spdf";
static int sn[NSUB], sl[NSUB];       /* the subshells in Madelung order */

static void madelung(void)
{
  int s, n, k = 0;
  for (s = 1; k < NSUB; s++)          /* s = n + l */
    for (n = (s + 1) / 2; n <= s; n++) {
      int l = s - n;
      if (l < n && l <= 3 && k < NSUB) { sn[k] = n; sl[k] = l; k++; }
    }
}

/* electrons in each subshell for element z */
static void fill(int z, int e[NSUB])
{
  int k;
  for (k = 0; k < NSUB; k++) {
    int cap = 2 * (2 * sl[k] + 1);
    e[k] = z < cap ? z : cap;
    z -= e[k];
  }
}

/* the noble gas before z: the largest Z <= z - 1 whose last subshell is
 * a full p, or He */
static int noble(int z)
{
  int k, c = 0, best = 0;
  for (k = 0; k < NSUB && c < z; k++) {
    c += 2 * (2 * sl[k] + 1);
    if ((sl[k] == 1 || (sn[k] == 1 && sl[k] == 0)) && c < z) best = c;
  }
  return best;
}

/* the configuration by shell: n, then l */
static void config(int z, char *s)
{
  int e[NSUB], k, n, l, len = 0;
  fill(z, e);
  s[0] = 0;
  for (n = 1; n <= 7; n++)
    for (l = 0; l < n && l <= 3; l++)
      for (k = 0; k < NSUB; k++)
        if (sn[k] == n && sl[k] == l && e[k])
          len += sprintf(s + len, "%s%d%c%d", len ? " " : "", n, L[l], e[k]);
}

/* by shell, but only the subshells not inside the noble core */
static void shortform(int z, char *s)
{
  int e[NSUB], core[NSUB], k, n, l, len, ng = noble(z);
  fill(z, e);
  fill(ng, core);
  len = ng ? sprintf(s, "[%s]", SYM[ng]) : 0;
  s[len] = 0;
  for (n = 1; n <= 7; n++)
    for (l = 0; l < n && l <= 3; l++)
      for (k = 0; k < NSUB; k++)
        if (sn[k] == n && sl[k] == l && e[k] > core[k])
          len += sprintf(s + len, "%s%d%c%d", len ? " " : "", n, L[l], e[k]);
}

static int period(int z)
{
  int e[NSUB], k, p = 0;
  fill(z, e);
  for (k = 0; k < NSUB; k++) if (e[k] && sn[k] > p) p = sn[k];
  return p;
}

/* group 1-18, or 0 for the f-block, from the last subshell filled:
 * s-block ns^k is group k (helium 18), p-block 12 + k, and a d-block
 * (n-1)d^k comes after ns^2, so group 2 + k */
static int group(int z)
{
  int e[NSUB], k, last = 0;
  fill(z, e);
  for (k = 0; k < NSUB; k++) if (e[k]) last = k;
  switch (sl[last]) {
  case 0: return z == 2 ? 18 : e[last];
  case 1: return 12 + e[last];
  case 2: return 2 + e[last];
  }
  return 0;
}

static int check(void)
{
  char s[200];
  int e[NSUB], k, sum = 0, n4 = 0;
  shortform(26, s);
  if (strcmp(s, "[Ar] 3d6 4s2") || period(26) != 4 || group(26) != 8) return 1;
  /* a second way: count the 26 electrons shell by shell from the filled
   * subshells, and check argon closes the third shell's s and p */
  fill(26, e);
  for (k = 0; k < NSUB; k++) {
    sum += e[k];
    if (sn[k] == 4) n4 += e[k];
  }
  fill(18, e);
  return !(sum == 26 && n4 == 2 && noble(26) == 18 && e[3] == 2 && e[4] == 6 &&
           !strcmp(SYM[26], "Fe") && group(8) == 16 && group(29) == 11);
}

int main(int argc, char **argv)
{
  int z = 26, e[NSUB], k, g, i, odd = 0;
  char s[200];

  madelung();
  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > 118) {
      fputs("usage: fact21 [-c] [Z]   (Z from 1 to 118)\n", stderr);
      return 2;
    }
    z = v;
  }
  for (i = 0; i < (int)(sizeof ODD / sizeof ODD[0]); i++) odd |= ODD[i] == z;

  if (z == 26)
    printf("fact 21: iron is element 26, in group 8 and period 4, with electron\n"
           "         configuration [Ar] 3d6 4s2\n\n");
  else
    printf("element %d, %s\n\n", z, SYM[z]);

  printf("the Madelung rule: fill subshells by lowest n + l, then lowest n\n\n");
  printf("  order  subshell  n+l  holds  electrons  total\n");
  fill(z, e);
  for (k = 0, i = 0; k < NSUB && e[k]; k++) {
    i += e[k];
    printf("  %5d  %6d%c  %4d  %5d  %9d  %5d\n", k + 1, sn[k], L[sl[k]], sn[k] + sl[k],
           2 * (2 * sl[k] + 1), e[k], i);
  }
  printf("\nin filling order: ");
  for (k = 0; k < NSUB && e[k]; k++) printf("%d%c%d ", sn[k], L[sl[k]], e[k]);
  config(z, s);
  printf("\nby shell:         %s\n", s);
  shortform(z, s);
  printf("short form:       %s\n", s);
  g = group(z);
  printf("\nZ = %d, %s: period %d, ", z, SYM[z], period(z));
  if (g) printf("group %d\n", g);
  else printf("f-block (no group number: a %s)\n", period(z) == 6 ? "lanthanide" : "actinide");

  if (z == 26) {
    printf("\n26 electrons: 18 in the argon core, then 4s takes 2 (n + l = 4) before\n"
           "3d (n + l = 5) takes the last 6; group = 6 d + 2 s = 8\n");
    printf("\niron is about 32.1%% of the Earth's mass, and the core is about 88.8%% iron\n"
           "(source: Guinness World Records, most common element of the Earth by mass)\n");
  }
  if (odd)
    printf("\nnote: %s is one of the elements whose measured ground state breaks the\n"
           "Madelung rule%s\n", SYM[z],
           z == 24 ? ": chromium is [Ar] 3d5 4s1" : z == 29 ? ": copper is [Ar] 3d10 4s1" : "");
  printf("\nthe rule's exceptions:");
  for (i = 0; i < (int)(sizeof ODD / sizeof ODD[0]); i++) printf(" %s", SYM[ODD[i]]);
  printf("\n(chromium [Ar] 3d5 4s1 and copper [Ar] 3d10 4s1 take an s electron into d)\n");
  return 0;
}
