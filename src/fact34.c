/* fact34.c - fact 34 of doc/facts.txt, as text.
 *
 *   1/26 = 0.0384615 384615 ..., repeating the 6 digits 384615.
 *
 * Long division of 1 by 26 brings down a 0 each step: the remainders
 * run 1 10 22 12 16 4 14 10 ..., and once 10 comes back the digits
 * repeat. 26 = 2 x 13: the 2 gives the one digit 0 before the repeat,
 * and the repeat is 6 digits long because 10^6 = 1 (mod 13) and no
 * smaller power is: 999999 = 13 x 76923. 384615 x 2 = 769230, and
 * 1/13 = 0.076923 076923 ...
 *
 *   ./fact34        show it: the long division step by step
 *   ./fact34 N      the same for 1/N (2 to 10^6)
 *   ./fact34 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 1000000

static int seen[MAXN];   /* step + 1 at which each remainder came */

/* digits of 1/n into d; returns the steps before the repeat in *pre and
 * the repeat length (0 if the division ends) */
static int divide(int n, char *d, int max, int *pre)
{
  int r = 1, step = 0;
  memset(seen, 0, sizeof(int) * n);
  while (r && !seen[r]) {
    seen[r] = step + 1;
    r *= 10;
    if (step < max) d[step] = '0' + r / n;
    r %= n;
    step++;
  }
  d[step < max ? step : max] = 0;
  *pre = r ? seen[r] - 1 : step;
  return r ? step - (seen[r] - 1) : 0;
}

static int check(void)
{
  char d[64];
  int pre, len = divide(26, d, 63, &pre), k, p = 1;
  for (k = 1; k <= 6; k++) { p = p * 10 % 13; if (p == 1 && k < 6) return 1; }
  return !(len == 6 && pre == 1 && !strcmp(d, "0384615") && p == 1 && 999999 == 13 * 76923 &&
           384615 * 26 == 9999990);
}

int main(int argc, char **argv)
{
  int n = 26, pre, len, r, step;
  static char d[MAXN + 1];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 2 || n > MAXN) {
      fprintf(stderr, "usage: fact34 [-c] [N]   (N from 2 to %d)\n", MAXN);
      return 2;
    }
  }
  len = divide(n, d, MAXN, &pre);
  if (n == 26) printf("fact 34: 1/26 = 0.0384615384615..., repeating the 6 digits 384615\n\n");
  printf("1/%d = 0.", n);
  if (pre + len <= 80) {
    printf("%.*s", pre, d);
    if (len) printf("(%.*s)", len, d + pre);
  } else {
    printf("%.*s...", 40, d);
  }
  printf("\n\n");
  if (len) printf("%d digit%s before the repeat, then %d repeating\n\n", pre, pre == 1 ? "" : "s", len);
  else printf("it ends after %d digit%s\n\n", pre, pre == 1 ? "" : "s");

  if (pre + len <= 40) {
    printf("the long division, bringing down a 0 each step:\n\n");
    for (r = 1, step = 0; step < pre + len + 1 && r; step++) {
      int q = r * 10 / n;
      printf("  %3d0 / %d = %d, remainder %d%s\n", r, n, q, r * 10 % n,
             step == pre + len - 1 && len ? "   (seen before: the digits repeat)" : "");
      r = r * 10 % n;
      if (step == pre + len - 1) break;
    }
  }
  if (n == 26)
    printf("\n26 = 2 x 13: 10^6 = 1 mod 13 (999999 = 13 x 76923), so the repeat is 6 long,\n"
           "and 1/13 = 0.(076923); 1/26 is half of it\n");
  return 0;
}
