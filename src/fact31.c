/* fact31.c - fact 31 of doc/facts.txt, as text.
 *
 *   Put 1 to 12 on the 12 points of a six-pointed star, the 6 tips and
 *   the 6 crossings, so that every line of four has the same sum: that
 *   sum is 26.
 *
 * Every number lies on exactly 2 of the 6 lines, so the six line sums
 * add up to 2 x (1 + ... + 12) = 156, and each is 156 / 6 = 26. A
 * search finds every arrangement: 960 of them, 80 when turns and
 * mirror images of the star count as the same.
 *
 *   ./fact31        show it: the sum argument, an arrangement drawn as a
 *                   star, and the count
 *   ./fact31 N      the Nth of the 80 different arrangements (1 to 80)
 *   ./fact31 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hexagram.h"

static void star(const int *s)
{
  /* tips 0 top, 1 upper left, 2 lower left, 3 bottom, 4 lower right,
   * 5 upper right; crossings 6 upper left of top ... going round */
  printf("                %2d\n", s[0]);
  printf("     %2d    %2d          %2d    %2d\n", s[1], s[6], s[11], s[5]);
  printf("         %2d                  %2d\n", s[7], s[10]);
  printf("     %2d    %2d          %2d    %2d\n", s[2], s[8], s[9], s[4]);
  printf("                %2d\n", s[3]);
}

static int check(void)
{
  int i, l, ok = 2 * 78 / 6 == 26 && 2 * 78 % 6 == 0;
  /* every cell on exactly two lines */
  for (i = 0; i < 12; i++) {
    int on = 0;
    for (l = 0; l < 24; l++) on += LINES[l / 4][l % 4] == i;
    ok = ok && on == 2;
  }
  hex_n = 0;
  hex_search(0, 26);
  ok = ok && hex_n == 960;
  for (i = 0; ok && i < hex_n && i < 1000; i++)
    for (l = 0; l < 6; l++)
      ok = ok && hex_sol[i][LINES[l][0]] + hex_sol[i][LINES[l][1]] +
                 hex_sol[i][LINES[l][2]] + hex_sol[i][LINES[l][3]] == 26;
  return !ok;
}

int main(int argc, char **argv)
{
  int pick = 1, i, k, l, s;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    pick = atoi(argv[1]);
    if (pick < 1 || pick > 80) {
      fprintf(stderr, "usage: fact31 [-c] [N]   (N from 1 to 80)\n");
      return 2;
    }
  }
  hex_search(0, 26);
  for (i = 0, k = 0; i < hex_n; i++)
    if (hex_first(hex_sol[i]) && ++k == pick) break;

  printf("fact 31: 1 to 12 on a six-pointed star with every line of four\n"
         "adding up to the same: the sum is 26\n\n");
  printf("each number is on 2 of the 6 lines, so the 6 sums together are\n"
         "2 x (1 + 2 + ... + 12) = 2 x 78 = 156, and one line is 156 / 6 = 26\n\n");
  printf("arrangement %d of the 80 (tips and crossings):\n\n", pick);
  star(hex_sol[i]);
  printf("\nthe six lines:\n\n");
  for (l = 0; l < 6; l++) {
    s = 0;
    printf("  ");
    for (k = 0; k < 4; k++) {
      printf(k ? " + %2d" : "%2d", hex_sol[i][LINES[l][k]]);
      s += hex_sol[i][LINES[l][k]];
    }
    printf(" = %d\n", s);
  }
  printf("\nthere are %d arrangements, %d up to turning and mirroring the star\n",
         hex_n, hex_n / 12);
  return 0;
}
