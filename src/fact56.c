/* fact56.c - fact 56 of doc/facts.txt, as text.
 *
 *   26 is the first repeated pattern of digits in pi: in
 *   3.14159265358979323846264..., 26 is at positions 7-8 and again at
 *   22-23, and no other pair of digits comes round twice so soon.
 *
 * Positions count the 3 as 1, so these are decimal places 6-7 and 21-22.
 * The 20 pairs that start at positions 2 to 21 are all different, and the
 * one at 22 is 26 again. Single digits repeat sooner (1 at positions 2
 * and 4); the first three digits to come round twice are 592 (positions
 * 5 and 62), four 0582 (51 and 133) and five 60943 (398 and 552). The
 * digits come from the spigot in pi.h.
 *
 *   ./fact56        show it: the digits with the two 26s marked, and the
 *                   pairs before the second one
 *   ./fact56 N      the first string of N digits to come round twice
 *                   (N from 1 to 5)
 *   ./fact56 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pi.h"

#define NDIG 1000

static unsigned char p[NDIG + 1];       /* p[k] is the digit at position k */

/* the digits at positions 1 to n as 3.1415..., with a line under them
 * marking the strings of len digits at a and b, and a ruler */
static void show(int n, int a, int b, int len)
{
  int k;
  printf("  ");
  for (k = 1; k <= n; k++) printf(k == 1 ? "%d." : "%d", p[k]);
  printf("...\n  ");
  for (k = 1; k <= n; k++)
    printf("%s%c", k == 2 ? " " : "", (k >= a && k < a + len) || (k >= b && k < b + len) ? '^' : ' ');
  printf("\n  ");
  for (k = 1; k <= n; k++) printf("%s%c", k == 2 ? " " : "", k % 10 == 0 ? '0' + k / 10 % 10 : k % 5 == 0 ? '.' : ' ');
  printf("   (position, in tens)\n");
}

static void digits(int at, int len, char *s)
{
  int k;
  for (k = 0; k < len; k++) s[k] = '0' + p[at + k];
  s[len] = 0;
}

static int check(void)
{
  static const char known[] = "31415926535897932384626433832795028841971693993751";
  int a, b, i, j, k;
  for (k = 0; known[k]; k++)
    if (p[k + 1] != known[k] - '0') return 1;
  if (!pi_firstrep(p, NDIG, 2, &a, &b) || a != 7 || b != 22 || p[7] != 2 || p[8] != 6) return 1;
  for (i = 2; i <= 21; i++)              /* the 20 pairs before it are all different */
    for (j = i + 1; j <= 21; j++)
      if (p[i] == p[j] && p[i + 1] == p[j + 1]) return 1;
  /* the other lengths, as the comment above says */
  if (!pi_firstrep(p, NDIG, 1, &a, &b) || a != 2 || b != 4) return 1;
  if (!pi_firstrep(p, NDIG, 3, &a, &b) || a != 5 || b != 62) return 1;
  if (!pi_firstrep(p, NDIG, 4, &a, &b) || a != 51 || b != 133) return 1;
  if (!pi_firstrep(p, NDIG, 5, &a, &b) || a != 398 || b != 552) return 1;
  return 0;
}

int main(int argc, char **argv)
{
  int a, b, n, k;
  char s[8], t[8];

  if (pi_digits(p + 1, NDIG)) { fprintf(stderr, "fact56: out of memory\n"); return 1; }
  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    n = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 1 || n > 5) {
      fprintf(stderr, "usage: fact56 [-c] [N]   (N from 1 to 5)\n");
      return 2;
    }
    pi_firstrep(p, NDIG, n, &a, &b);
    digits(a, n, s);
    printf("the first string of %d digit%s to come round twice in pi is %s,\n"
           "at positions %d and %d (decimal places %d and %d)\n\n",
           n, n == 1 ? "" : "s", s, a, b, a - 1, b - 1);
    if (b + n <= 70) show(b + n + 2, a, b, n);
    return 0;
  }
  printf("fact 56: 26 is the first repeated pattern of digits in pi, the first\n"
         "pair of digits to come round a second time\n\n");
  show(40, 7, 22, 2);
  printf("\nPositions count the 3 as 1, so the 26s are at decimal places 6-7 and 21-22.\n\n"
         "the pairs starting at positions 2 to 22:\n\n");
  for (k = 2; k <= 22; k++) {
    digits(k, 2, s);
    printf("  %2d  %s%s", k, s, k == 22 ? "   26 again, first at 7\n" : (k - 1) % 7 == 0 ? "\n" : "    ");
  }
  printf("\nthe first string of N digits to come round twice:\n\n"
         "   N   digits   positions\n");
  for (n = 1; n <= 5; n++) {
    pi_firstrep(p, NDIG, n, &a, &b);
    digits(a, n, t);
    printf("  %2d   %-6s   %3d and %3d\n", n, t, a, b);
  }
  return 0;
}
