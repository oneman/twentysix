/* fact36.c - fact 36 of doc/facts.txt, as text.
 *
 *   2^26 - 1 = 67,108,863 = 3 x 2731 x 8191.
 *
 * 2^26 - 1 is 26 ones in binary. As 2^26 - 1 = (2^13 - 1)(2^13 + 1) it
 * splits into 8191, a Mersenne prime, and 8193 = 3 x 2731. Each prime
 * factor p belongs to a divisor d of 26: d is the smallest power with
 * 2^d = 1 (mod p). 3 belongs to 2 (2^2 - 1 = 3), 8191 to 13, and 2731
 * to 26 itself, so 2731 = 1 (mod 26): 2731 = 105 x 26 + 1.
 *
 *   ./fact36        show it, with the order of 2 for each prime factor
 *   ./fact36 N      the same for 2^N - 1 (1 to 64)
 *   ./fact36 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;
typedef unsigned __int128 u128;

static u64 mulmod(u64 a, u64 b, u64 m) { return (u64)((u128)a * b % m); }

static u64 powmod(u64 a, u64 e, u64 m)
{
  u64 r = 1 % m;
  a %= m;
  while (e) { if (e & 1) r = mulmod(r, a, m); a = mulmod(a, a, m); e >>= 1; }
  return r;
}

static int isprime(u64 n)
{
  static const u64 bases[12] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };
  u64 d = n - 1;
  int s = 0, i, j;
  if (n < 2) return 0;
  for (i = 0; i < 12; i++) if (n % bases[i] == 0) return n == bases[i];
  while (!(d & 1)) { d >>= 1; s++; }
  for (i = 0; i < 12; i++) {      /* deterministic below 2^64 */
    u64 x = powmod(bases[i], d, n);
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
  if (n % 2 == 0) return 2;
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
  if (isprime(n)) { f[k++] = n; return k; }
  p = rho(n);
  k = factor(p, f, k);
  return factor(n / p, f, k);
}

static int order2(u64 p, int n)   /* smallest d with 2^d = 1 mod p, d | n */
{
  int d;
  for (d = 1; d <= n; d++)
    if (n % d == 0 && powmod(2, d, p) == 1) return d;
  return 0;
}

static int cmp(const void *a, const void *b)
{
  u64 x = *(const u64 *)a, y = *(const u64 *)b;
  return x < y ? -1 : x > y;
}

static int check(void)
{
  u64 f[64];
  int k = factor((1ULL << 26) - 1, f, 0);
  qsort(f, k, sizeof *f, cmp);
  return !(k == 3 && f[0] == 3 && f[1] == 2731 && f[2] == 8191 && 3ULL * 2731 * 8191 == 67108863 &&
           8191ULL * 8193 == 67108863 && isprime(8191) && isprime(2731) && 2731 % 26 == 1 &&
           order2(2731, 26) == 26 && order2(8191, 26) == 13 && order2(3, 26) == 2);
}

int main(int argc, char **argv)
{
  int n = 26, k, i;
  u64 m, f[64];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 1 || n > 64) {
      fprintf(stderr, "usage: fact36 [-c] [N]   (N from 1 to 64)\n");
      return 2;
    }
  }
  m = n == 64 ? ~0ULL : (1ULL << n) - 1;
  if (n == 26) printf("fact 36: 2^26 - 1 = 67,108,863 = 3 x 2731 x 8191\n\n");
  printf("2^%d - 1 in binary is %d ones: ", n, n);
  for (i = 0; i < n; i++) putchar('1');
  printf("\n\n2^%d - 1 = %llu", n, m);
  k = factor(m, f, 0);
  qsort(f, k, sizeof *f, cmp);
  for (i = 0; i < k; i++) printf(i ? " x %llu" : " = %llu", f[i]);
  printf("\n");
  if (n % 2 == 0 && n < 64)
    printf("        = (2^%d - 1)(2^%d + 1) = %llu x %llu\n", n / 2, n / 2,
           (1ULL << (n / 2)) - 1, (1ULL << (n / 2)) + 1);
  printf("\neach prime factor p, with the smallest d where 2^d - 1 is a multiple of p:\n\n");
  for (i = 0; i < k; i++) {
    int d;
    if (i && f[i] == f[i - 1]) continue;
    d = order2(f[i], n);
    printf("  %20llu   d = %2d   ", f[i], d);
    if (d == n) printf("new at %d: p = %llu x %d + 1\n", n, (f[i] - 1) / n, n);
    else printf("already divides 2^%d - 1 = %llu\n", d, (1ULL << d) - 1);
  }
  return 0;
}
