/* fact58.c - fact 58 of doc/facts.txt, as text.
 *
 *   33 is the first occurrence of zero in pi: the first 0 is at position
 *   33, and 0 is the last of the ten digits to appear.
 *
 * 3.14159265358979323846264338327950... Positions count the 3 as 1, so
 * the 0 is at decimal place 32. The other nine digits are all in by
 * position 14: 3 at 1, 1 at 2, 4 at 3, 5 at 5, 9 at 6, 2 at 7, 6 at 8,
 * 8 at 12 and 7 at 14. Of the 100 pairs of digits the last to appear is
 * 68, at position 606, and of the 1000 strings of three, 483 at position
 * 8554. The digits come from the spigot in pi.h.
 *
 *   ./fact58        show it: the digits with where each first appears
 *   ./fact58 N      where every string of N digits first appears, and
 *                   which is last (N from 1 to 3; 3 takes a few seconds)
 *   ./fact58 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pi.h"

#define NDIG 10000

static unsigned char p[NDIG + 1];       /* p[k] is the digit at position k */
static int first[1000];

static int check(void)
{
  int last, v;
  if (pi_firsts(p, 1000, 1, first, &last) != 10 || last != 0 || first[0] != 33) return 1;
  for (v = 1; v <= 9; v++)
    if (first[v] > 14) return 1;
  if (first[3] != 1 || first[7] != 14) return 1;
  if (pi_firsts(p, 1000, 2, first, &last) != 100 || last != 68 || first[68] != 606) return 1;
  return 0;
}

static void width(int len, int v, char *s)
{
  snprintf(s, 8, "%0*d", len, v);
}

int main(int argc, char **argv)
{
  int n = 1, len, last, seen, v, k, order[1000], m;
  char s[8];

  if (argc > 1 && !strcmp(argv[1], "-c")) {
    if (pi_digits(p + 1, 1000)) return 1;
    return check();
  }
  if (argc > 1) {
    char *end;
    n = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 1 || n > 3) {
      fprintf(stderr, "usage: fact58 [-c] [N]   (N from 1 to 3)\n");
      return 2;
    }
  }
  len = n == 3 ? NDIG : 1000;
  if (pi_digits(p + 1, len)) { fprintf(stderr, "fact58: out of memory\n"); return 1; }
  seen = pi_firsts(p, len, n, first, &last);
  if (argc > 1) {
    width(n, last, s);
    printf("all %d strings of %d digit%s are in the first %d positions of pi;\n"
           "the last to appear is %s, at position %d (decimal place %d)\n",
           seen, n, n == 1 ? "" : "s", first[last] + n - 1, s, first[last], first[last] - 1);
    if (n == 3) return 0;
    printf("\nin the order they appear, with their positions:\n\n");
  } else {
    printf("fact 58: 33 is the first occurrence of zero in pi: the first 0 is at\n"
           "position 33, the last of the ten digits to appear\n\n  ");
    for (k = 1; k <= 40; k++) printf(k == 1 ? "%d." : "%d", p[k]);
    printf("...\n  ");
    for (k = 1; k <= 40; k++) {
      int f = first[p[k]] == k;
      printf("%s%c", k == 2 ? " " : "", f ? (p[k] ? '-' : '^') : ' ');
    }
    printf("\n  ");
    for (k = 1; k <= 40; k++) printf("%s%c", k == 2 ? " " : "", k % 10 == 0 ? '0' + k / 10 % 10 : k % 5 == 0 ? '.' : ' ');
    printf("   (position, in tens)\n\n"
           "- the first of each other digit, ^ the first 0. Positions count the 3 as 1,\n"
           "so the 0 is at decimal place 32.\n\nthe digits in the order they appear:\n\n");
  }
  for (m = 0, k = 1; k <= len; k++)      /* the values in order of first position */
    for (v = 0; v < (n == 1 ? 10 : 100); v++)
      if (first[v] == k) order[m++] = v;
  for (k = 0; k < m; k++) {
    width(n, order[k], s);
    printf("  %s at %3d%s", s, first[order[k]], k == m - 1 || k % 6 == 5 ? "\n" : "   ");
  }
  if (argc == 1) printf("\nthe last pair of digits to appear is 68, at position 606 (fact58 2)\n");
  return 0;
}
