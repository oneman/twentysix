/* fact57.c - fact 57 of doc/facts.txt, as text.
 *
 *   Position 26 of pi holds the first single digit repeated: the 33 at
 *   positions 25 and 26 is the first time a digit comes twice in a row.
 *   It comes just after 26 repeats (fact 56).
 *
 * 3.14159265358979323846264 33 8327... Positions count the 3 as 1, so
 * the 33 is at decimal places 24 and 25. The second 26 of fact 56 ends
 * at position 23, two before. The first three in a row is 111 at
 * positions 154 to 156, and the first four, five and six in a row are
 * all in the 999999 at positions 763 to 768 (decimal places 762 to 767),
 * the Feynman point. The digits come from the spigot in pi.h.
 *
 *   ./fact57        show it: the digits with the 33 and the 26s marked
 *   ./fact57 N      the first run of N equal digits (N from 2 to 6)
 *   ./fact57 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pi.h"

#define NDIG 1000

static unsigned char p[NDIG + 1];       /* p[k] is the digit at position k */

/* positions from to n as digits, with a line marking from a to b and
 * one marking from c to d */
static void show(int from, int n, int a, int b, int c, int d)
{
  int k;
  printf("  %s", from == 1 ? "" : "...");
  for (k = from; k <= n; k++) printf(k == 1 ? "%d." : "%d", p[k]);
  printf("...\n  %s", from == 1 ? "" : "   ");
  for (k = from; k <= n; k++)
    printf("%s%c", k == 2 ? " " : "", k >= a && k <= b ? '^' : k >= c && k <= d ? '-' : ' ');
  printf("\n  %s", from == 1 ? "" : "   ");
  for (k = from; k <= n; k++) printf("%s%c", k == 2 ? " " : "", k % 10 == 0 ? '0' + k / 10 % 10 : k % 5 == 0 ? '.' : ' ');
  printf("   (position, in tens)\n");
}

static int check(void)
{
  int a, b, k;
  if (pi_firstrun(p, NDIG, 2) != 25 || p[25] != 3 || p[26] != 3) return 1;
  for (k = 1; k < 25; k++)               /* no two equal side by side before */
    if (p[k] == p[k + 1]) return 1;
  /* 26 comes round again first, ending at 23 */
  if (!pi_firstrep(p, NDIG, 2, &a, &b) || b != 22 || b + 1 >= 25) return 1;
  if (pi_firstrun(p, NDIG, 3) != 154 || p[154] != 1) return 1;
  for (k = 4; k <= 6; k++)
    if (pi_firstrun(p, NDIG, k) != 763) return 1;
  for (k = 763; k <= 768; k++)
    if (p[k] != 9) return 1;
  return p[769] == 9;
}

int main(int argc, char **argv)
{
  int n, a, k;

  if (pi_digits(p + 1, NDIG)) { fprintf(stderr, "fact57: out of memory\n"); return 1; }
  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    n = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 2 || n > 6) {
      fprintf(stderr, "usage: fact57 [-c] [N]   (N from 2 to 6)\n");
      return 2;
    }
    a = pi_firstrun(p, NDIG, n);
    printf("the first run of %d equal digits in pi is ", n);
    for (k = 0; k < n; k++) printf("%d", p[a]);
    printf(", at positions %d to %d\n(decimal places %d to %d)\n\n", a, a + n - 1, a - 1, a + n - 2);
    if (a < 40) show(1, 40, a, a + n - 1, 0, 0);
    else show(a / 10 * 10 - 20, a / 10 * 10 + 30, a, a + n - 1, 0, 0);
    return 0;
  }
  printf("fact 57: position 26 of pi holds the first single digit repeated: 33 at\n"
         "positions 25 and 26 is the first time a digit comes twice in a row\n\n");
  show(1, 40, 25, 26, 22, 23);
  printf("\n^ the 33, - the second 26 of fact 56, which ends two places before.\n"
         "Positions count the 3 as 1, so the 33 is at decimal places 24 and 25.\n\n"
         "the first run of N equal digits:\n\n   N   digits    positions\n");
  for (n = 2; n <= 6; n++) {
    a = pi_firstrun(p, NDIG, n);
    printf("  %2d   %d x %d     %3d to %3d%s\n", n, n, p[a], a, a + n - 1,
           n == 6 ? "   the Feynman point" : "");
  }
  return 0;
}
