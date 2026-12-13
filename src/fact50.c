/* fact50.c - fact 50 of doc/facts.txt, as text.
 *
 *   There are no twin primes between 26^2 = 676 and 28^2 = 784, and 26 is
 *   the only n for which there are none between n^2 and (n + 2)^2.
 *
 * Twin primes are two primes 2 apart, like 11 and 13. Between 676 and
 * 784 there are 15 primes, 677 to 773, and no two of them are 2 apart.
 * Every other n, up to 10^4 here, has at least one twin pair between n^2
 * and (n + 2)^2, and the count grows with n (about 4n / (ln n)^2 times
 * 1.32, by Hardy and Littlewood), so a second gap like this one is not
 * expected.
 *
 *   ./fact50        show it: the primes from 676 to 784 and their gaps,
 *                   and the n up to 3000 with the fewest twins
 *   ./fact50 N      count twins between n^2 and (n + 2)^2 for every n up
 *                   to N (to 10^4)
 *   ./fact50 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *comp;    /* comp[i]: i is not prime */
static long top;

static int sieve(long lim)
{
  long i, j;
  comp = calloc(lim + 1, 1);
  if (!comp) return -1;
  top = lim;
  comp[0] = comp[1] = 1;
  for (i = 2; i <= lim / i; i++)
    if (!comp[i]) for (j = i * i; j <= lim; j += i) comp[j] = 1;
  return 0;
}

/* twin pairs p, p + 2 with n^2 < p and p + 2 < (n + 2)^2 */
static long twins(long n)
{
  long p, k = 0;
  for (p = n * n + 1; p + 2 < (n + 2) * (n + 2); p++) k += !comp[p] && !comp[p + 2];
  return k;
}

static int check(void)
{
  long n;
  if (sieve(3002L * 3002)) return 1;
  for (n = 1; n <= 3000; n++) if ((twins(n) == 0) != (n == 26)) return 1;
  return 0;
}

int main(int argc, char **argv)
{
  long lim = 3000, n, p, last = 0, best[8], bn[8], i;
  int nb = 0;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    lim = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || lim < 1 || lim > 10000) {
      fprintf(stderr, "usage: fact50 [-c] [N]   (N from 1 to 10^4)\n");
      return 2;
    }
  }
  if (sieve((lim + 2) * (lim + 2) > 800 ? (lim + 2) * (lim + 2) : 800)) return 1;
  if (argc == 1) {
    printf("fact 50: there are no twin primes between 26^2 = 676 and 28^2 = 784, and 26\n"
           "is the only n with none between n^2 and (n + 2)^2\n\n"
           "the primes from 676 to 784 and the gap before each:\n\n");
    for (p = 676; p <= 784; p++)
      if (!comp[p]) {
        printf("  %ld%s", p, last ? "" : "\n");
        if (last) printf("  (+%ld)\n", p - last);
        last = p;
      }
    printf("\nno gap is 2: the nearest twins are 659, 661 below and 809, 811 above\n\n");
  }
  for (i = 0; i < 8; i++) best[i] = -1;
  printf("n with the fewest twin pairs between n^2 and (n + 2)^2, n from 1 to %ld:\n\n", lim);
  for (n = 1; n <= lim; n++) {
    long t = twins(n);
    if (nb < 8 || t < best[nb - 1]) {
      int j = nb < 8 ? nb++ : 7;
      while (j > 0 && best[j - 1] > t) { best[j] = best[j - 1]; bn[j] = bn[j - 1]; j--; }
      best[j] = t; bn[j] = n;
    }
  }
  for (i = 0; i < nb; i++)
    printf("  n = %4ld  (%ld to %ld)  %ld twin pair%s\n", bn[i], bn[i] * bn[i], (bn[i] + 2) * (bn[i] + 2),
           best[i], best[i] == 1 ? "" : "s");
  return 0;
}
