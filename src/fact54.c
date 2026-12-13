/* fact54.c - fact 54 of doc/facts.txt, as text.
 *
 *   Of the first 100 primes, 26 end in 3: more than end in 1, 7 or 9,
 *   which have 24 each.
 *
 * Past 2 and 5 every prime ends in 1, 3, 7 or 9, and in the long run
 * each takes a quarter (Dirichlet). The first 100 primes are 2, 5, and
 * 98 others split 24 + 26 + 24 + 24. Early on 3 and 7 tend to lead and 1
 * to lag, which is Chebyshev's bias: 3 and 7 are not squares mod 10.
 *
 *   ./fact54        show it: the first 100 primes by their last digit
 *   ./fact54 N      the count for the first N primes (to 10^7)
 *   ./fact54 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the last digits of the first n primes */
static long *primes(long n, long *cnt)
{
  long lim = n < 10 ? 40 : (long)(n * 20.0), k = 0, i, j;
  unsigned char *comp;
  long *p = malloc(sizeof *p * n);
  for (;;) {
    comp = calloc(lim + 1, 1);
    if (!comp || !p) return NULL;
    memset(cnt, 0, 10 * sizeof *cnt);
    for (k = 0, i = 2; i <= lim && k < n; i++) {
      if (comp[i]) continue;
      p[k++] = i;
      cnt[i % 10]++;
      if (i <= lim / i) for (j = i * i; j <= lim; j += i) comp[j] = 1;
    }
    free(comp);
    if (k == n) return p;
    lim *= 2;
  }
}

static int check(void)
{
  long cnt[10], *p = primes(100, cnt);
  int ok = p && p[99] == 541 && cnt[3] == 26 && cnt[1] == 24 && cnt[7] == 24 && cnt[9] == 24 &&
           cnt[2] == 1 && cnt[5] == 1;
  free(p);
  return !ok;
}

int main(int argc, char **argv)
{
  long n = 100, cnt[10], *p, i;
  static const int d[6] = { 1, 3, 7, 9, 2, 5 };

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    n = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 1 || n > 10000000) {
      fprintf(stderr, "usage: fact54 [-c] [N]   (N from 1 to 10^7)\n");
      return 2;
    }
  }
  p = primes(n, cnt);
  if (!p) return 1;
  if (argc == 1) {
    printf("fact 54: of the first 100 primes, 26 end in 3, more than end in 1, 7 or 9\n"
           "(24 each)\n\n");
    for (i = 0; i < 100; i++) printf("%5ld%s", p[i], i % 10 == 9 ? "\n" : "");
    printf("\n");
  }
  printf("the first %ld primes (up to %ld) by last digit:\n\n", n, p[n - 1]);
  for (i = 0; i < 6; i++)
    if (cnt[d[i]] || d[i] < 5) printf("  ends in %d: %8ld   %5.2f%%\n", d[i], cnt[d[i]], 100.0 * cnt[d[i]] / n);
  free(p);
  return 0;
}
