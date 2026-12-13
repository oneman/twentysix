/* bigmr.h - Miller-Rabin for big odd numbers, no library needed.
 *
 * Numbers are arrays of BIG_LIMBS 32-bit limbs, least significant first.
 * Multiplication mod n is Montgomery's, so a test of a 700-bit number
 * takes a few milliseconds. Shared by fact45 and fact45x.
 */
#ifndef BIGMR_H
#define BIGMR_H

#include <stdint.h>
#include <string.h>

#define BIG_LIMBS 40          /* 1280 bits, over 380 digits */

typedef struct { uint32_t v[BIG_LIMBS]; int n; } big;   /* n limbs in use */

static void big_set(big *a, uint32_t x, int n) { memset(a, 0, sizeof *a); a->v[0] = x; a->n = n; }

/* a = a * m + c */
static void big_muladd(big *a, uint32_t m, uint32_t c)
{
  uint64_t carry = c;
  int i;
  for (i = 0; i < BIG_LIMBS; i++) {
    uint64_t t = (uint64_t)a->v[i] * m + carry;
    a->v[i] = (uint32_t)t;
    carry = t >> 32;
  }
  for (a->n = BIG_LIMBS; a->n > 1 && !a->v[a->n - 1]; a->n--) ;
}

/* remainder of a by a small d */
static uint32_t big_mod(const big *a, uint32_t d)
{
  uint64_t r = 0;
  int i;
  for (i = a->n - 1; i >= 0; i--) r = ((r << 32) | a->v[i]) % d;
  return (uint32_t)r;
}

static int big_cmp(const uint32_t *a, const uint32_t *b, int n)
{
  int i;
  for (i = n - 1; i >= 0; i--)
    if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
  return 0;
}

static void big_sub(uint32_t *a, const uint32_t *b, int n)   /* a -= b */
{
  int64_t borrow = 0;
  int i;
  for (i = 0; i < n; i++) {
    int64_t t = (int64_t)a[i] - b[i] - borrow;
    borrow = t < 0;
    a[i] = (uint32_t)t;
  }
}

/* r = a b / 2^(32 n) mod m, Montgomery's way; ninv = -m^-1 mod 2^32 */
static void mont(uint32_t *r, const uint32_t *a, const uint32_t *b, const uint32_t *m,
                 int n, uint32_t ninv)
{
  uint32_t t[BIG_LIMBS + 2];
  int i, j;
  memset(t, 0, sizeof t);
  for (i = 0; i < n; i++) {
    uint64_t c = 0, u;
    for (j = 0; j < n; j++) {
      uint64_t s = (uint64_t)a[j] * b[i] + t[j] + c;
      t[j] = (uint32_t)s; c = s >> 32;
    }
    c += t[n]; t[n] = (uint32_t)c; t[n + 1] = (uint32_t)(c >> 32);
    u = (uint32_t)(t[0] * ninv);
    c = ((uint64_t)u * m[0] + t[0]) >> 32;
    for (j = 1; j < n; j++) {
      uint64_t s = u * m[j] + t[j] + c;
      t[j - 1] = (uint32_t)s; c = s >> 32;
    }
    c += t[n]; t[n - 1] = (uint32_t)c;
    t[n] = t[n + 1] + (uint32_t)(c >> 32);
  }
  if (t[n] || big_cmp(t, m, n) >= 0) big_sub(t, m, n);
  memcpy(r, t, sizeof(uint32_t) * n);
}

/* 1 if odd n > 3 passes the strong probable prime test to each base */
static int big_mr(const big *nn, const uint32_t *bases, int nb)
{
  int n = nn->n, s = 0, i, b, k, bit;
  const uint32_t *m = nn->v;
  uint32_t ninv = 1, one[BIG_LIMBS], mone[BIG_LIMBS], r2[BIG_LIMBS], d[BIG_LIMBS];
  uint32_t x[BIG_LIMBS], base[BIG_LIMBS];

  for (i = 0; i < 5; i++) ninv *= 2 - m[0] * ninv;   /* m^-1 mod 2^32 */
  ninv = -ninv;
  /* one = 2^(32n) mod m, by doubling 1 that many times */
  memset(one, 0, sizeof one); one[0] = 1;
  for (i = 0; i < 32 * n; i++) {
    uint32_t c = 0;
    for (k = 0; k < n; k++) { uint32_t t = one[k] >> 31; one[k] = one[k] << 1 | c; c = t; }
    if (c || big_cmp(one, m, n) >= 0) big_sub(one, m, n);
  }
  memcpy(r2, one, sizeof one);           /* r2 = 2^(64n) mod m */
  for (i = 0; i < 32 * n; i++) {
    uint32_t c = 0;
    for (k = 0; k < n; k++) { uint32_t t = r2[k] >> 31; r2[k] = r2[k] << 1 | c; c = t; }
    if (c || big_cmp(r2, m, n) >= 0) big_sub(r2, m, n);
  }
  memcpy(mone, m, sizeof(uint32_t) * n);
  big_sub(mone, one, n);                 /* -1 in Montgomery form */
  memcpy(d, m, sizeof(uint32_t) * n);
  d[0] &= ~1u;                           /* d = m - 1, then strip 2s */
  while (!(d[s / 32] >> (s % 32) & 1)) s++;

  for (b = 0; b < nb; b++) {
    memset(base, 0, sizeof base); base[0] = bases[b];
    mont(base, base, r2, m, n, ninv);    /* into Montgomery form */
    memcpy(x, one, sizeof(uint32_t) * n);
    for (bit = 32 * n - 1; bit >= s; bit--) {     /* x = base^(d >> s) */
      mont(x, x, x, m, n, ninv);
      if (d[bit / 32] >> (bit % 32) & 1) mont(x, x, base, m, n, ninv);
    }
    if (!big_cmp(x, one, n) || !big_cmp(x, mone, n)) continue;
    for (k = 1; k < s; k++) {
      mont(x, x, x, m, n, ninv);
      if (!big_cmp(x, mone, n)) break;
    }
    if (k >= s) return 0;
  }
  return 1;
}

#endif
