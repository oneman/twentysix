/* fact36x.c - fact 36 of doc/facts.txt, in an X window.
 *
 *   2^26 - 1 = 67,108,863 = 3 x 2731 x 8191.
 *
 *   ./fact36x       2^26 - 1 as a row of 26 ones; below it the same ones
 *                   cut into 2 blocks of 13 (so 8191 divides it) and into
 *                   13 blocks of 2 (so 3 does); then each prime factor
 *                   with the first d where 2^d - 1 is a multiple of it
 *   ./fact36x N     the same for 2^N - 1 (2 to 64)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

typedef unsigned long long u64;
typedef unsigned __int128 u128;

static int n = 26;
static const unsigned BLK[4] = { 0x7fb4ff, 0x8fd18f, 0xe5a0ff, 0x6fdcdc };

static u64 mulmod(u64 a, u64 b, u64 m) { return (u64)((u128)a * b % m); }
static u64 powmod(u64 a, u64 e, u64 m)
{
  u64 r = 1 % m;
  while (e) { if (e & 1) r = mulmod(r, a, m); a = mulmod(a, a, m); e >>= 1; }
  return r;
}

/* the prime factors, by trial division with a cutoff and then a check
 * that what is left is prime (Miller-Rabin, exact below 2^64) */
static int prime(u64 v)
{
  static const u64 b[12] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };
  u64 d = v - 1;
  int s = 0, i, j;
  if (v < 2) return 0;
  for (i = 0; i < 12; i++) if (v % b[i] == 0) return v == b[i];
  while (!(d & 1)) { d >>= 1; s++; }
  for (i = 0; i < 12; i++) {
    u64 x = powmod(b[i], d, v);
    if (x == 1 || x == v - 1) continue;
    for (j = 1; j < s && x != v - 1; j++) x = mulmod(x, x, v);
    if (x != v - 1) return 0;
  }
  return 1;
}

/* every prime factor of 2^n - 1 is 1 more than a multiple of its d,
 * which divides n; try p = k d + 1 for each divisor d */
static int factors(int nn, u64 *f)
{
  u64 m = nn == 64 ? ~0ULL : (1ULL << nn) - 1, p;
  int k = 0, d;
  for (d = 1; d <= nn && m > 1; d++) {
    if (nn % d) continue;
    for (p = d + 1; p * p <= m && p < 50000000ULL; p += d) {
      if (p < 3 || !(p & 1)) { if (p != 3 || d > 2) continue; }
      while (m % p == 0) { f[k++] = p; m /= p; }
    }
  }
  if (m > 1) f[k++] = m;   /* left over: prime or not checked */
  return k;
}

static int order(u64 p, int nn)
{
  int d;
  for (d = 1; d <= nn; d++) if (nn % d == 0 && powmod(2, d, p) == 1) return d;
  return 0;
}

static int cmp(const void *a, const void *b)
{
  u64 x = *(const u64 *)a, y = *(const u64 *)b;
  return x < y ? -1 : x > y;
}

static void row(int x, int y, int u, int blocks, int len, const char *label)
{
  int i;
  for (i = 0; i < blocks * len; i++) {
    fw_fill(x + i * u + 1, y, u - 2, u - 2, BLK[(i / len) % 4]);
    fx_ctext(x + i * u, y + (u - FW_CHAR_H) / 2, u, "1", DARK);
  }
  fw_text(x + blocks * len * u + 12, y + (u - FW_CHAR_H) / 2, label, FG);
}

static void draw(int w, int h)
{
  u64 m = n == 64 ? ~0ULL : (1ULL << n) - 1, f[64];
  int y, u, k, i, len, d, lines = 0;
  char buf[200];

  if (n == 26) snprintf(buf, sizeof buf, "fact 36: 2^26 - 1 = 67,108,863 = 3 x 2731 x 8191");
  else snprintf(buf, sizeof buf, "2^%d - 1 = %llu", n, m);
  y = fx_head(w, h, buf, "left/right: the power before or after   escape or q: quit");
  u = (w - 2 * MARGIN - 40 * FW_CHAR_W) / n;
  if (u > 26) u = 26;
  if (u < 3) u = 3;
  snprintf(buf, sizeof buf, "%d ones = 2^%d - 1", n, n);
  row(MARGIN, y, u, 1, n, buf);
  y += u + 14;
  fw_text(MARGIN, y, "cut into equal blocks of d ones, 2^n - 1 is a multiple of 2^d - 1:", DIM);
  y += FW_CHAR_H + 8;
  for (d = 2; d < n && lines < 6; d++) {
    if (n % d) continue;
    snprintf(buf, sizeof buf, "%d blocks of %d: a multiple of 2^%d - 1 = %llu", n / d, d, d, (1ULL << d) - 1);
    row(MARGIN, y, u, n / d, d, buf);
    y += u + 8;
    lines++;
  }
  y += 14;
  k = factors(n, f);
  qsort(f, k, sizeof *f, cmp);
  len = snprintf(buf, sizeof buf, "2^%d - 1 = %llu =", n, m);
  for (i = 0; i < k; i++) len += snprintf(buf + len, sizeof buf - len, i ? " x %llu" : " %llu", f[i]);
  fw_text(MARGIN, y, buf, HOT);
  y += 2 * FW_CHAR_H;
  fw_text(MARGIN, y, "prime factor p        first d with 2^d - 1 a multiple of p", DIM);
  for (i = 0; i < k; i++) {
    if (i && f[i] == f[i - 1]) continue;
    y += FW_CHAR_H + 4;
    d = order(f[i], n);
    if (!prime(f[i])) snprintf(buf, sizeof buf, "%20llu   (not split further here)", f[i]);
    else if (d == n) snprintf(buf, sizeof buf, "%20llu   %2d: new at %d, so p = %llu x %d + 1", f[i], d, n,
                              (f[i] - 1) / n, n);
    else snprintf(buf, sizeof buf, "%20llu   %2d: already in 2^%d - 1", f[i], d, d);
    fw_text(MARGIN, y, buf, d == n ? HOT : FG);
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 2 && n + step <= 64) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 2 || n > 64) { fprintf(stderr, "usage: fact36x [N]   (N from 2 to 64)\n"); return 2; }
  }
  if (fx_open("fact36x", "twentysix fact 36: 2^26 - 1")) return 1;
  fw_run(draw, key);
  return 0;
}
