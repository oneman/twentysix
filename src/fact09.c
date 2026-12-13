/* fact09.c - fact 9 of doc/facts.txt, as text.
 *
 *   26 is the smallest number that is not a palindrome but whose square
 *   is: 26^2 = 676.
 *
 * A palindrome reads the same both ways in base 10. The next such
 * numbers are 264 (69696) and 307 (94249).
 *
 *   ./fact09        show it: the squares from 1 to 26^2, and every such
 *                   number up to 10^5 with its square
 *   ./fact09 N      list them up to N instead (1 to 10^8)
 *   ./fact09 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 100000000ULL

static u64 reverse(u64 v)
{
  u64 r = 0;
  for (; v; v /= 10) r = r * 10 + v % 10;
  return r;
}

static int pal(u64 v) { return reverse(v) == v; }

/* the same test on the digits as a string, for the check */
static int palstr(u64 v)
{
  char s[32];
  int i, j;
  snprintf(s, sizeof s, "%llu", v);
  for (i = 0, j = (int)strlen(s) - 1; i < j; i++, j--)
    if (s[i] != s[j]) return 0;
  return 1;
}

static int check(void)
{
  u64 v;
  for (v = 1; v < 26; v++)    /* nothing smaller does it */
    if (!palstr(v) && palstr(v * v)) return 1;
  return !(!pal(26) && pal(676) && !palstr(26) && palstr(676) && 26 * 26 == 676 &&
           pal(264 * 264) && pal(307 * 307) && !pal(264) && !pal(307));
}

int main(int argc, char **argv)
{
  u64 lim = 100000, v, k = 0;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long long a = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || argv[1][0] == '-' || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact09 [-c] [N]   (N from 1 to 10^8)\n");
      return 2;
    }
    lim = a;
  }
  printf("fact 9: 26 is the smallest number that is not a palindrome but whose "
         "square is: 26^2 = 676\n\n");
  printf("the squares up to 26^2 (P: a palindrome):\n\n");
  for (v = 1; v <= 26; v++) {
    printf("%s%2llu %s  %3llu", v % 4 == 1 ? "  " : "       ", v, pal(v) ? "P" : " ", v * v);
    if (pal(v * v)) printf(" P");
    else if (v % 4) printf("  ");
    if (v % 4 == 0) printf("\n");
  }
  printf("    <- 26 is not, 676 is\n");

  printf("\nnumbers up to %llu that are not palindromes but have a palindrome square:\n\n", lim);
  for (v = 1; v <= lim; v++)
    if (pal(v * v) && !pal(v)) {
      k++;
      printf("  %10llu^2 = %llu\n", v, v * v);
    }
  if (!k) printf("  none\n");
  printf("\n%llu found\n", k);
  return 0;
}
