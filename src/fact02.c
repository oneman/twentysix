/* fact02.c - fact 2 of doc/facts.txt, as text.
 *
 *   26 is the sum of the first four odd primes: 3 + 5 + 7 + 11 = 26.
 *
 *   ./fact02        show it: the sum, the alphabet cut into runs of 3, 5,
 *                   7 and 11 letters, and the running sums of the odd
 *                   primes, where 26 is the fourth
 *   ./fact02 N      the sum of the first N odd primes instead
 *   ./fact02 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 1000
#define SUMS 12    /* running sums listed (at least N) */

static unsigned odd[MAXN + SUMS];   /* the odd primes, odd[0] = 3 */

static void find(unsigned n)
{
  unsigned k = 0, c, d;
  for (c = 3; k < n; c += 2) {
    for (d = 3; d * d <= c && c % d; d += 2) ;
    if (d * d > c) odd[k++] = c;
  }
}

static int check(void)
{
  unsigned c, d, k = 0, sum = 0;
  /* by trial division again, from 2, skipping the even prime */
  for (c = 2; k < 4; c++) {
    for (d = 2; d * d <= c && c % d; d++) ;
    if (d * d > c && c % 2) { sum += c; k++; }
  }
  find(4);
  return !(sum == 26 && odd[0] == 3 && odd[1] == 5 && odd[2] == 7 && odd[3] == 11 &&
           odd[0] + odd[1] + odd[2] + odd[3] == 26);
}

int main(int argc, char **argv)
{
  unsigned n = 4, k, sum = 0, list;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long v = strtoul(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > MAXN) {
      fprintf(stderr, "usage: fact02 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = v;
  }
  list = n > SUMS ? n : SUMS;
  find(list);
  for (k = 0; k < n; k++) sum += odd[k];

  if (n == 4)
    printf("fact 2: 26 is the sum of the first four odd primes\n\n  ");
  else
    printf("the sum of the first %u odd primes is %u\n\n  ", n, sum);
  if (n <= 16) {
    for (k = 0; k < n; k++) printf(k ? " + %u" : "%u", odd[k]);
  } else {
    printf("%u + %u + ... + %u", odd[0], odd[1], odd[n - 1]);
  }
  printf(" = %u\n\n", sum);

  if (sum == 26) {
    /* the 26 letters, one run of letters for each prime */
    char line[80];
    int c = 'a', len = 0;
    printf("  ");
    for (k = 0; k < n; k++) {
      unsigned i;
      for (i = 0; i < odd[k]; i++) putchar(c++);
      if (k + 1 < n) putchar(' ');
    }
    /* each prime under the middle of its run */
    for (k = 0; k < n; k++) {
      int w = odd[k] + 1, d = odd[k] >= 10 ? 2 : 1, pre = (w - 1 - d) / 2;
      len += snprintf(line + len, sizeof line - len, "%*s%u%*s", pre, "", odd[k],
                      w - pre - d, "");
    }
    while (len && line[len - 1] == ' ') line[--len] = 0;
    printf("\n  %s", line);
    printf("\n\n  the alphabet is cut into runs of %u, %u, %u and %u letters\n\n",
           odd[0], odd[1], odd[2], odd[3]);
  }

  printf("odd prime   value   running sum\n");
  for (k = 0, sum = 0; k < list; k++) {
    sum += odd[k];
    if (list > 40 && k >= 10 && k + 10 < list) {
      if (k == 10) printf("  ...\n");
      continue;
    }
    printf("%9u %7u %13u%s\n", k + 1, odd[k], sum,
           k + 1 == n ? (sum == 26 ? "   <- 26" : "   <-") : "");
  }
  return 0;
}
