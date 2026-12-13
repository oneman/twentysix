/* fact45.c - fact 45 of doc/facts.txt, as text.
 *
 *   26, then k zeros, then 3 is prime for k = 0, 2, 3, 5, 14, 26, 74,
 *   101, 110 and 114, and for no other k up to 199.
 *
 * 263, 26003 (the 2861st prime, with 25999 four below it), 260003 (the
 * 22838th, with 260009 six above it), 26000003, 26 000000000000 003 (17
 * digits, between the primes 25999999999999969 and 26000000000000051),
 * and 26 with 26 zeros and a 3 (29 digits). None of these numbers is
 * ever a multiple of 2, 3 or 5: the digits add up to 11 and the last is
 * 3. 2603 = 19 x 137, 2600003 = 7 x 61 x 6089, 260000003 = 13903 x
 * 18701.
 *
 * The test is Miller-Rabin to the 13 prime bases 2 to 41, done here with
 * no big-number library (bigmr.h). Below 3.3 x 10^24, k up to 22, those
 * bases make it a proof; above that a pass is a probable prime, with no
 * number known that passes and is not prime.
 *
 *   ./fact45        show it: k from 0 to 30, each number prime or with
 *                   its factors, and the small ones placed among primes
 *   ./fact45 N      k from 0 to N (0 to 300)
 *   ./fact45 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bigmr.h"

typedef unsigned long long u64;
typedef unsigned __int128 u128;

static const uint32_t BASES[13] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41 };

static void number(int k, big *a)
{
  int i;
  big_set(a, 26, 1);
  for (i = 0; i <= k; i++) big_muladd(a, 10, 0);
  big_muladd(a, 1, 3);
}

static int bigprime(int k)
{
  big a;
  uint32_t p;
  number(k, &a);
  for (p = 7; p < 2000; p += 2)
    if (big_mod(&a, p) == 0) return a.n == 1 && a.v[0] == p;
  return big_mr(&a, BASES, 13);
}

static u64 mulmod(u64 a, u64 b, u64 m) { return (u64)((u128)a * b % m); }
static u64 powmod(u64 a, u64 e, u64 m)
{
  u64 r = 1;
  a %= m;
  while (e) { if (e & 1) r = mulmod(r, a, m); a = mulmod(a, a, m); e >>= 1; }
  return r;
}

static int prime64(u64 n)
{
  u64 d = n - 1;
  int s = 0, i, j;
  if (n < 2) return 0;
  for (i = 0; i < 12; i++) if (n % BASES[i] == 0) return n == BASES[i];
  while (!(d & 1)) { d >>= 1; s++; }
  for (i = 0; i < 12; i++) {
    u64 x = powmod(BASES[i], d, n);
    if (x == 1 || x == n - 1) continue;
    for (j = 1; j < s && x != n - 1; j++) x = mulmod(x, x, n);
    if (x != n - 1) return 0;
  }
  return 1;
}

static u64 gcd(u64 a, u64 b) { while (b) { u64 t = a % b; a = b; b = t; } return a; }

static u64 rho(u64 n)
{
  u64 c, x, y, d;
  for (c = 1;; c++) {
    x = y = 2; d = 1;
    while (d == 1) {
      x = (mulmod(x, x, n) + c) % n;
      y = (mulmod(y, y, n) + c) % n;
      y = (mulmod(y, y, n) + c) % n;
      d = gcd(x > y ? x - y : y - x, n);
    }
    if (d != n) return d;
  }
}

static int factor(u64 n, u64 *f, int k)
{
  u64 p;
  if (n == 1) return k;
  for (p = 2; p < 1000; p++)
    while (n % p == 0) { f[k++] = p; n /= p; }
  if (n == 1) return k;
  if (prime64(n)) { f[k++] = n; return k; }
  p = rho(n);
  k = factor(p, f, k);
  return factor(n / p, f, k);
}

static int cmp(const void *a, const void *b)
{
  u64 x = *(const u64 *)a, y = *(const u64 *)b;
  return x < y ? -1 : x > y;
}

static u64 value(int k) { u64 v = 26; while (k-- >= 0) v *= 10; return v + 3; }   /* k <= 16 */

static unsigned pi(unsigned n)   /* primes up to n */
{
  unsigned char *c = calloc(n + 1, 1);
  unsigned i, j, k = 0;
  for (i = 2; i <= n; i++) {
    if (c[i]) continue;
    k++;
    for (j = i; (u64)j * i <= n; j++) c[j * i] = 1;
  }
  free(c);
  return k;
}

static void print(int k)
{
  int i;
  printf("26");
  for (i = 0; i < k; i++) putchar('0');
  putchar('3');
}

static int check(void)
{
  static const int want[10] = { 0, 2, 3, 5, 14, 26, 74, 101, 110, 114 };
  int k, w = 0, i;
  u64 f[64], v;
  for (k = 0; k < 200; k++) {
    big a;
    number(k, &a);
    /* digit sum 11 and last digit 3: never a multiple of 2, 3 or 5 */
    if (big_mod(&a, 2) == 0 || big_mod(&a, 3) != 2 || big_mod(&a, 5) != 3) return 1;
    if (bigprime(k) != (w < 10 && want[w] == k)) return 1;
    if (w < 10 && want[w] == k) w++;
    if (k <= 16 && bigprime(k) != prime64(value(k))) return 1;
  }
  if (w != 10) return 1;
  if (pi(26003) != 2861 || pi(260003) != 22838) return 1;
  for (v = 25999 + 2; v < 26003; v++) if (prime64(v)) return 1;
  if (!prime64(25999) || !prime64(260009) || prime64(260005) || prime64(260007)) return 1;
  v = value(14);
  if (!prime64(25999999999999969ULL) || !prime64(26000000000000051ULL)) return 1;
  for (i = 1; i < 34; i++) if (prime64(v - i) && v - i > 25999999999999969ULL) return 1;
  for (i = 1; i < 48; i++) if (prime64(v + i)) return 1;
  if (factor(2603, f, 0) != 2 || factor(2600003, f, 0) != 3 || factor(260000003, f, 0) != 2) return 1;
  return 0;
}

int main(int argc, char **argv)
{
  int top = 30, k, i, nf;
  u64 f[64];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    top = atoi(argv[1]);
    if (top < 0 || top > 300) {
      fprintf(stderr, "usage: fact45 [-c] [N]   (N from 0 to 300)\n");
      return 2;
    }
  }
  printf("fact 45: 26, then k zeros, then 3 is prime for k = 0, 2, 3, 5, 14, 26, 74,\n"
         "101, 110 and 114, and for no other k up to 199\n\n");
  for (k = 0; k <= top; k++) {
    int p = bigprime(k);
    printf("  %3d  ", k);
    if (k <= 40) { print(k); printf("%*s", 44 - (k + 3), ""); }
    else printf("26 0...0 3 (%d digits)%*s", k + 3, 44 - 22 - (k + 3 >= 100), "");
    if (p) printf("prime%s\n", k <= 22 ? "" : " (probable)");
    else if (k <= 16) {
      nf = factor(value(k), f, 0);
      qsort(f, nf, sizeof *f, cmp);
      for (i = 0; i < nf; i++) printf(i ? " x %llu" : "%llu", f[i]);
      putchar('\n');
    } else {
      big a;
      uint32_t q;
      number(k, &a);
      for (q = 7; q < 1000000 && big_mod(&a, q); q += 2) ;
      if (q < 1000000) printf("%u x ...\n", q);
      else printf("composite\n");
    }
  }
  if (top >= 14) {
    printf("\n  26003 is prime number %u; the prime before it is 25999, 4 below\n", pi(26003));
    printf("  260003 is prime number %u; the prime after it is 260009, 6 above\n", pi(260003));
    printf("  26000000000000003 lies between the primes 25999999999999969 and 26000000000000051\n");
    printf("  every one has digit sum 11 and ends in 3, so 2, 3 and 5 never divide it\n");
  }
  return 0;
}
