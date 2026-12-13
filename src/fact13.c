/* fact13.c - fact 13 of doc/facts.txt, as text.
 *
 *   26 is the 5th telephone number: there are 26 ways to connect 5
 *   people by phone calls in pairs, some left out.
 *
 * Each call joins two people and nobody is on two calls at once. With
 * no calls there is 1 way, with one call C(5,2) = 10, with two calls
 * 5 x 3 = 15 (leave one out, then pair the other four 3 ways): 26. These
 * are the involutions of 5 things, the permutations that are their own
 * inverse. The counts 1, 1, 2, 4, 10, 26, 76, ... obey
 * T(n) = T(n-1) + (n-1) T(n-2): the last person is off the phone, or
 * calls one of the other n-1.
 *
 *   ./fact13        show it: every way for 5 people A..E, by the number
 *                   of calls, and the counts against the recurrence
 *   ./fact13 N      the same for N people (1 to 14; listed up to 7)
 *   ./fact13 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 14
#define LIST 7

static int n = 5, mate[MAXN];     /* mate[i] = who i calls, or i */
static long bycalls[MAXN / 2 + 1];
static int pass, listing;         /* pass k lists the ways with k calls */
static long shown, num;   /* in this group, in all */
static int lastlen;

static void found(void)
{
  int i, calls = 0;
  for (i = 0; i < n; i++) calls += mate[i] > i;
  if (pass < 0) { bycalls[calls]++; return; }
  if (calls != pass) return;
  if (listing) {
    char s[64];
    int k = 0;
    for (i = 0; i < n; i++)
      if (mate[i] > i) k += sprintf(s + k, "%s%c-%c", k ? " " : "", 'A' + i, 'A' + mate[i]);
    if (!k) strcpy(s, "-");
    if (shown % (calls >= 2 ? 4 : 6) == 0) printf("\n  ");
    else printf("%*s", (calls >= 2 ? 12 : 5) - lastlen, "");
    shown++;
    lastlen = printf("%4ld  %s", ++num, s) - 6;
  }
}

/* give everyone from i on a mate, or none */
static void ways(int i)
{
  int j;
  if (i == n) { found(); return; }
  if (mate[i] >= 0) { ways(i + 1); return; }
  for (j = i + 1; j < n; j++)
    if (mate[j] < 0) {
      mate[i] = j; mate[j] = i;
      ways(i + 1);
      mate[j] = -1;
    }
  mate[i] = i;
  ways(i + 1);
  mate[i] = -1;
}

static long count(int people)
{
  long t = 0;
  int k;
  n = people;
  memset(bycalls, 0, sizeof bycalls);
  memset(mate, -1, sizeof mate);
  pass = -1;
  ways(0);
  for (k = 0; k <= n / 2; k++) t += bycalls[k];
  return t;
}

/* T(n) = T(n-1) + (n-1) T(n-2) */
static long tel(int m)
{
  long a = 1, b = 1, c;
  int i;
  for (i = 2; i <= m; i++) { c = b + (i - 1) * a; a = b; b = c; }
  return b;
}

static int check(void)
{
  int p[5], i, ok = 1;
  long brute = 0;
  for (i = 0; i <= 10; i++) ok = ok && count(i) == tel(i);
  /* every permutation of 5 that is its own inverse, counted directly */
  for (p[0] = 0; p[0] < 5; p[0]++) for (p[1] = 0; p[1] < 5; p[1]++)
  for (p[2] = 0; p[2] < 5; p[2]++) for (p[3] = 0; p[3] < 5; p[3]++)
  for (p[4] = 0; p[4] < 5; p[4]++) {
    int seen = 0, inv = 1;
    for (i = 0; i < 5; i++) seen |= 1 << p[i];
    for (i = 0; i < 5; i++) inv = inv && p[p[i]] == i;
    brute += seen == 31 && inv;
  }
  return !(ok && brute == 26 && count(5) == 26 && tel(5) == 26 && tel(6) == 76);
}

static long choose(int a, int b)
{
  long r = 1;
  int i;
  for (i = 1; i <= b; i++) r = r * (a - b + i) / i;
  return r;
}

int main(int argc, char **argv)
{
  static const char *word[] = { "no calls", "one call", "two calls", "three calls",
                                "four calls", "five calls", "six calls", "seven calls" };
  int people = 5, k, m;
  long total;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > MAXN) {
      fprintf(stderr, "usage: fact13 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    people = v;
  }
  total = count(people);

  if (people == 5)
    printf("fact 13: 26 is the 5th telephone number: there are 26 ways to connect\n"
           "5 people by phone calls in pairs, some left out\n\n");
  else
    printf("%ld ways to connect %d people by phone calls in pairs, some left out\n\n",
           total, people);
  printf("people A..%c; each call joins two of them, nobody is on two calls.\n"
         "for k calls choose the 2k people on the phone, C(%d,2k) ways, then pair\n"
         "them up, 1 x 3 x ... x (2k-1) ways\n", 'A' + people - 1, people);

  for (k = 0, num = 0; k <= people / 2; k++) {
    long dbl = 1;                 /* (2k-1)!!, the pairings of 2k people */
    for (m = 2 * k - 1; m > 1; m -= 2) dbl *= m;
    printf("\n%s: C(%d,%d) x %ld = %ld", k < 8 ? word[k] : "calls", people, 2 * k, dbl,
           bycalls[k]);
    if (choose(people, 2 * k) * dbl != bycalls[k]) printf("  (miscount!)");
    if (people <= LIST) {
      memset(mate, -1, sizeof mate);
      pass = k; listing = 1; shown = 0;
      ways(0);
      listing = 0;
      putchar('\n');
    }
  }
  printf("\n%ld ways in all\n", total);

  printf("\nT(n) = T(n-1) + (n-1) T(n-2): person n is off the phone, leaving T(n-1)\n"
         "ways for the rest, or calls one of the other n-1, leaving T(n-2)\n\n");
  printf("   n        T(n)  enumerated\n");
  for (m = 0; m <= people + 2 && m <= MAXN; m++) {
    long e = count(m);
    printf("%4d %11ld %11ld%s\n", m, tel(m), e, m == people ? "   <-" : "");
  }
  return 0;
}
