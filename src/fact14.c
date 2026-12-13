/* fact14.c - fact 14 of doc/facts.txt, as text.
 *
 *   26 is the 5th cake number: 5 plane cuts divide a cube into at most
 *   26 pieces.
 *
 * The most pieces from n plane cuts is (n^3 + 5n + 6) / 6, which is
 * C(n,0) + C(n,1) + C(n,2) + C(n,3): 1, 2, 4, 8, 15, 26, 42, ... Why:
 * cut number n is a plane that the n-1 cuts before it cross in n-1
 * lines, which divide it into at most 1 + (n-1) + C(n-1,2) pieces (the
 * lazy caterer's numbers, the same thing one dimension down), and each
 * of those splits one piece of the cube in two. For 5 cuts: 15 + 11 = 26.
 *
 *   ./fact14        show it: the table up to 10 cuts, both formulas and
 *                   the count cut by cut
 *   ./fact14 N      the table up to N cuts (0 to 200)
 *   ./fact14 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 200

static long long choose(long long n, int k)
{
  long long r = 1;
  int i;
  if (k > n) return 0;
  for (i = 1; i <= k; i++) r = r * (n - k + i) / i;
  return r;
}

static long long cake(long long n) { return (n * n * n + 5 * n + 6) / 6; }
static long long binsum(long long n, int top)
{
  long long s = 0;
  int k;
  for (k = 0; k <= top; k++) s += choose(n, k);
  return s;
}

static int check(void)
{
  long long n, pieces = 1;
  for (n = 0; n <= 10000; n++) {
    if (n > 0) pieces += binsum(n - 1, 2);   /* the new cut, cut by n-1 lines */
    if ((n * n * n + 5 * n + 6) % 6 || cake(n) != binsum(n, 3) || cake(n) != pieces) return 1;
  }
  return !(cake(5) == 26 && binsum(5, 3) == 1 + 5 + 10 + 10 && binsum(4, 2) == 11 &&
           cake(4) == 15);
}

int main(int argc, char **argv)
{
  long long top = 10, n, prev = 1;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 0 || v > MAXN) {
      fprintf(stderr, "usage: fact14 [-c] [N]   (N from 0 to %d)\n", MAXN);
      return 2;
    }
    top = v;
  }

  printf("fact 14: 26 is the 5th cake number: 5 plane cuts divide a cube into at\n"
         "most 26 pieces\n\n");
  printf("the most pieces from n plane cuts of a cube (or any lump) is\n"
         "(n^3 + 5n + 6) / 6 = C(n,0) + C(n,1) + C(n,2) + C(n,3)\n\n");
  printf("cut n is a plane that the n-1 cuts before it cross in n-1 lines, making\n"
         "at most 1 + (n-1) + C(n-1,2) pieces of it (the lazy caterer's number, the\n"
         "same question one dimension down), and each splits a piece in two\n\n");
  printf("%5s %14s   %-36s %s\n", "cuts", "(n^3+5n+6)/6", "C(n,0)+C(n,1)+C(n,2)+C(n,3)",
         "pieces before + made by cut n");
  for (n = 0; n <= top; n++) {
    char sum[64];
    long long add = n ? binsum(n - 1, 2) : 0;
    if (top > 30 && n > 12 && n + 8 <= top) {
      if (n == 13) printf("  ...\n");
      prev += add;
      continue;
    }
    snprintf(sum, sizeof sum, "%lld + %lld + %lld + %lld = %lld", choose(n, 0), choose(n, 1),
             choose(n, 2), choose(n, 3), binsum(n, 3));
    if (n == 0) printf("%5lld %14lld   %-36s %lld (the whole cube)", n, cake(n), sum, prev);
    else printf("%5lld %14lld   %-36s %lld + %lld = %lld", n, cake(n), sum, prev, add, prev + add);
    prev += add;
    printf("%s\n", n == 5 ? "   <-" : "");
  }
  if (top >= 5)
    printf("\n5 cuts: (125 + 25 + 6) / 6 = 156 / 6 = 26 = 1 + 5 + 10 + 10 = 15 + 11\n");
  return 0;
}
