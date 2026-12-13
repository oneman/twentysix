/* fact49.c - fact 49 of doc/facts.txt, as text.
 *
 *   There are 26 minimal primes in base 10: every prime has one of them
 *   among its digits, in order though not always side by side, and none
 *   of the 26 has another inside it.
 *
 * They are 2 3 5 7 11 19 41 61 89 409 449 499 881 991 6469 6949 9001
 * 9049 9649 9949 60649 666649 946669 60000049 66000049 66600049
 * (Shallit 2000; OEIS A071062). That every prime, however long, holds one
 * is Shallit's proof; here it is checked for every prime up to 10^7.
 *
 *   ./fact49        show it: the 26, that each is prime and none holds
 *                   another, and how many primes up to 10^7 hold each
 *   ./fact49 N      the same count for the primes up to N (to 10^8)
 *   ./fact49 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *mp[26] = { "2", "3", "5", "7", "11", "19", "41", "61", "89", "409", "449",
  "499", "881", "991", "6469", "6949", "9001", "9049", "9649", "9949", "60649", "666649",
  "946669", "60000049", "66000049", "66600049" };

/* is a's digits a subsequence of b's */
static int sub(const char *a, const char *b)
{
  for (; *b && *a; b++) if (*a == *b) a++;
  return !*a;
}

static int isprime(long n)
{
  long p;
  if (n < 2) return 0;
  for (p = 2; p * p <= n; p++) if (n % p == 0) return 0;
  return 1;
}

/* for each prime up to lim, the first (shortest) minimal prime inside it;
 * returns the number of primes with none (it should be 0) */
static long tally(long lim, long *cnt, long *primes)
{
  unsigned char *comp = calloc(lim + 1, 1);
  long i, j, none = 0;
  char s[24];
  *primes = 0;
  if (!comp) return -1;
  for (i = 2; i <= lim; i++) {
    if (comp[i]) continue;
    if (i <= lim / i) for (j = i * i; j <= lim; j += i) comp[j] = 1;
    ++*primes;
    snprintf(s, sizeof s, "%ld", i);
    for (j = 0; j < 26 && !sub(mp[j], s); j++) ;
    if (j < 26) cnt[j]++; else none++;
  }
  free(comp);
  return none;
}

static int minimal(void)
{
  int i, j;
  for (i = 0; i < 26; i++) {
    if (!isprime(atol(mp[i]))) return 0;
    for (j = 0; j < 26; j++) if (i != j && sub(mp[j], mp[i])) return 0;
  }
  return 1;
}

static int check(void)
{
  long cnt[26] = { 0 }, np;
  return !(minimal() && tally(1000000, cnt, &np) == 0 && np == 78498);
}

int main(int argc, char **argv)
{
  long lim = 10000000, cnt[26] = { 0 }, np, none;
  int i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    lim = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || lim < 2 || lim > 100000000) {
      fprintf(stderr, "usage: fact49 [-c] [N]   (N from 2 to 10^8)\n");
      return 2;
    }
  }
  printf("fact 49: there are 26 minimal primes in base 10: every prime has one of them\n"
         "among its digits, in order, and none of them has another\n\n");
  printf("each is prime and holds none of the others: %s\n\n", minimal() ? "yes" : "NO");
  none = tally(lim, cnt, &np);
  printf("the %ld primes up to %ld, by the first of the 26 found in them:\n\n", np, lim);
  for (i = 0; i < 26; i++) printf("  %2d  %9s  %9ld\n", i + 1, mp[i], cnt[i]);
  printf("\nprimes with none of them: %ld\n", none);
  printf("\nonly the digits 0 1 4 6 8 9 can hide a long one: any 2 3 5 7 is one by\n"
         "itself, so 60000049 needs a prime made of 6, 0, 4 and 9 alone\n");
  return 0;
}
