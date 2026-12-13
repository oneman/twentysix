/* fact51.c - fact 51 of doc/facts.txt, as text.
 *
 *   26, the 10th semiprime, is below 29, the 10th prime, and 10 is the
 *   first n where the nth semiprime is below the nth prime. Only once
 *   more, 33 > 31 at n = 11, is the semiprime the larger; from n = 12 on
 *   it is always the smaller (checked to n = 10^6).
 *
 * A semiprime is a product of two primes, the same or not: 4, 6, 9, 10,
 * 14, 15, 21, 22, 25, 26. The first nine are each above the prime with
 * the same place (4 > 2, ..., 25 > 23), then 26 < 29, 33 > 31, and
 * then the semiprimes stay below for good. Semiprimes
 * thin out more slowly than primes, about n log log n / log n of them
 * below n against n / log n primes, so they stay ahead.
 *
 *   ./fact51        show it: the first 30 primes and semiprimes side by
 *                   side
 *   ./fact51 N      the Nth prime and semiprime (to 10^6)
 *   ./fact51 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIM 16000000L

static int *pr, *sp, npr, nsp;

static int make(void)
{
  unsigned char *omega = calloc(LIM + 1, 1);    /* number of prime factors, with repeats */
  long i, j;
  if (!omega) return -1;
  pr = malloc(sizeof *pr * 1100000);
  sp = malloc(sizeof *sp * 4000000);
  if (!pr || !sp) return -1;
  for (i = 2; i <= LIM; i++) {
    if (omega[i] == 0) {           /* prime */
      long q;
      if (npr < 1100000) pr[npr++] = i;
      for (q = i; q <= LIM; q *= i) {
        for (j = q; j <= LIM; j += q) if (omega[j] < 9) omega[j]++;
        if (q > LIM / i) break;
      }
    }
    if (omega[i] == 2 && nsp < 4000000) sp[nsp++] = i;
  }
  free(omega);
  return 0;
}

static int check(void)
{
  int n;
  if (make() || npr < 1000000) return 1;
  for (n = 1; n <= 1000000; n++) if ((sp[n - 1] < pr[n - 1]) != (n == 10 || n >= 12)) return 1;
  return !(sp[9] == 26 && pr[9] == 29 && sp[8] == 25 && pr[8] == 23);
}

int main(int argc, char **argv)
{
  int n;
  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (make()) return 1;
  if (argc > 1) {
    char *end;
    long k = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || k < 1 || k > 1000000) {
      fprintf(stderr, "usage: fact51 [-c] [N]   (N from 1 to 10^6)\n");
      return 2;
    }
    printf("prime %ld is %d, semiprime %ld is %d: the semiprime is %s\n", k, pr[k - 1], k, sp[k - 1],
           sp[k - 1] < pr[k - 1] ? "smaller" : "larger");
    return 0;
  }
  printf("fact 51: 26, the 10th semiprime, is below 29, the 10th prime; 10 is the first\n"
         "n where the nth semiprime is the smaller; after 33 > 31 at n = 11 it is\n"
         "always the smaller\n\n");
  printf("   n  prime  semiprime\n");
  for (n = 1; n <= 30; n++)
    printf("  %2d  %5d  %5d   %s%s\n", n, pr[n - 1], sp[n - 1], sp[n - 1] < pr[n - 1] ? "semiprime smaller" :
           "prime smaller", n == 10 ? "   <- first, 26 < 29" : n == 11 ? "   <- the last time the prime is" : "");
  return 0;
}
