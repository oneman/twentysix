/* fact35.c - fact 35 of doc/facts.txt, as text.
 *
 *   26 reaches 1 in 10 steps of the Collatz rule: 26 13 40 20 10 5 16
 *   8 4 2 1.
 *
 * The rule halves an even number and turns an odd n into 3n + 1. Every
 * number tried so far reaches 1 (that all do is the open Collatz
 * conjecture). From 26 it takes 2 triplings and 8 halvings, and
 * 26 x 3^2 / 2^8 = 0.91 is near 1, give or take the +1s. Exactly six
 * numbers reach 1 in 10 steps: 24 26 160 168 170 1024; working back
 * from 1, a step back doubles m, or, when m = 4 (mod 6), also takes it
 * to (m - 1) / 3.
 *
 *   ./fact35        show it: the path from 26 and the steps for 1 to 30
 *   ./fact35 N      the path from N (1 to 10^15)
 *   ./fact35 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

static int steps(u64 n)
{
  int k = 0;
  while (n != 1) { n = n % 2 ? 3 * n + 1 : n / 2; k++; }
  return k;
}

static int check(void)
{
  static const u64 path[11] = { 26, 13, 40, 20, 10, 5, 16, 8, 4, 2, 1 };
  u64 n = 26;
  int i;
  for (i = 0; i < 10; i++) {
    if (n != path[i]) return 1;
    n = n % 2 ? 3 * n + 1 : n / 2;
  }
  {
    /* working back from 1: the numbers 10 steps away */
    u64 lvl[64] = { 1 }, nx[64];
    int nl = 1, d, m, c;
    for (d = 0; d < 10; d++) {
      for (m = 0, c = 0; m < nl; m++) {
        nx[c++] = 2 * lvl[m];
        if (lvl[m] % 6 == 4 && lvl[m] > 4) nx[c++] = (lvl[m] - 1) / 3;
      }
      memcpy(lvl, nx, sizeof(u64) * c);
      nl = c;
    }
    for (m = 0, c = 0; m < nl; m++) c += lvl[m] == 26;
    return !(n == 1 && steps(26) == 10 && nl == 6 && c == 1);
  }
}

int main(int argc, char **argv)
{
  u64 n = 26, v, top;
  int up = 0, down = 0, k, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    n = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 1 || n > 1000000000000000ULL) {
      fprintf(stderr, "usage: fact35 [-c] [N]   (N from 1 to 10^15)\n");
      return 2;
    }
  }
  if (n == 26) printf("fact 35: 26 reaches 1 in 10 steps of the Collatz rule\n\n"
                      "halve an even number, turn an odd n into 3n + 1:\n\n");
  for (v = n, top = n, k = 0; ; k++) {
    if (k < 200 || v == 1) {
      printf("  %3d  %-10llu", k, v);
      if (v != 1) printf(v % 2 ? "   odd:  3 x %llu + 1\n" : "   even: %llu / 2\n", v);
      else putchar('\n');
    } else if (k == 200) printf("  ...\n");
    if (v == 1) break;
    if (v % 2) { v = 3 * v + 1; up++; } else { v /= 2; down++; }
    if (v > top) top = v;
  }
  printf("\n%llu reaches 1 in %d steps, %d of them 3n + 1 and %d halvings; the highest "
         "point is %llu\n", n, k, up, down, top);
  if (n == 26) {
    printf("\nthe steps for 1 to 30:\n\n");
    for (i = 1; i <= 30; i++) printf(i == 26 ? " [%d:%d]" : " %d:%d", i, steps(i));
    printf("\n\nexactly six numbers take 10 steps: 24 26 160 168 170 1024\n");
  }
  return 0;
}
