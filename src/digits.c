/*
 * digits - write the first digits of pi, phi or the square root of 26
 *
 * usage: digits [-n digits] [-f pi | phi | sqrt26]
 *        digits -h
 *
 * -n is how many digits, from 1 to 2^32 (2^32 can be written like that), 32
 * unless given.  The digits before the decimal point count, and the point
 * itself is not written: digits -n 5 gives 31415.  The last digit is cut
 * off, not rounded.
 *
 * It needs no library for the long numbers.  How it goes:
 *
 *  - Numbers are kept in base B = 10^18, so there is no conversion to
 *    decimal at the end.
 *  - Products are number theoretic transforms modulo three primes of a bit
 *    under 2^49.4, put together with the Chinese remainder theorem.  All of
 *    it is exact.  The residues are doubles and a product modulo p is
 *    a * b - round(a * b / p) * p, done without error by fused multiply-adds,
 *    which the compiler can turn into vectors.
 *  - pi is the Chudnovsky series, summed by binary splitting.
 *  - Square roots and the one division are Newton's iteration, which doubles
 *    the number of right digits in each step.  phi is (1 + sqrt 5) / 2.
 *  - A few more limbs (18 digits each) are worked out than are written.
 *
 * When a product would not fit in memory it is cut in pieces, which is
 * slower but gives the same digits.
 */
#define _DEFAULT_SOURCE
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#ifdef __GLIBC__
#include <malloc.h>
#endif
#ifdef _OPENMP
#include <omp.h>
#else
static int omp_get_thread_num(void) { return 0; }
static int omp_get_num_threads(void) { return 1; }
#endif

typedef uint64_t u64;
__extension__ typedef unsigned __int128 u128;

#define MAXDIGITS 4294967296ULL         /* 2^32 */
#define LIMB  18                        /* decimal digits in a limb */
#define B     1000000000000000000ULL    /* 10^18 */

static void die(const char *msg)
{
  fprintf(stderr, "digits: %s\n", msg);
  exit(1);
}

static void *get(size_t bytes)
{
  const size_t huge = (size_t)1 << 21;
  void *p;

  if (bytes < 2 * huge) {
    if (posix_memalign(&p, 64, bytes + 64)) die("out of memory");
  } else {
    bytes = (bytes + huge - 1) / huge * huge;
    if (posix_memalign(&p, huge, bytes)) die("out of memory");
#ifdef MADV_HUGEPAGE
    madvise(p, bytes, MADV_HUGEPAGE);
#endif
  }
  return p;
}

/* x / B and x % B, for x < B 2^64: Moller and Granlund's division by a
 * constant, with B shifted up so that its top bit is set */
static inline u64 divb(u128 x, u64 *rem)
{
  const u64 d = B << 4;
  const u64 v = (u64)(~(u128)0 / d);    /* less 2^64 */
  u64 hi = (u64)(x >> 60), lo = (u64)x << 4, q, r;
  u128 t = (u128)v * hi + (((u128)hi << 64) | lo);

  q = (u64)(t >> 64) + 1;
  r = lo - q * d;
  if (r > (u64)t) { q--; r += d; }
  if (r >= d) { q++; r -= d; }
  *rem = r >> 4;
  return q;
}

/* ---- residues modulo the three primes --------------------------------- */

#define S  8                    /* how many transforms go side by side */
#define MAXLOG 20

typedef double vec[S];

struct mod { double p, pinv; };

static struct mod mods[3];
static u64 prime[3], gen[3];                    /* a generator of each */
static double inv0_1, inv0_2, inv1_2;           /* 1 / p0 mod p1, ... */
static double *tab[3][2][MAXLOG + 1];           /* twiddles by direction */
static double quarter[3][2];                    /* the 4th roots of 1 */

/* The result is within about p of 0 as long as |a b| < 2 p^2. */
static inline double mulm(double a, double b, struct mod m)
{
  double h = a * b, l = fma(a, b, -h), q = rint(h * m.pinv);
  return fma(-q, m.p, h) + l;
}

static inline double red(double a, struct mod m)
{
  return fma(-rint(a * m.pinv), m.p, a);
}

static u64 powi(u64 a, u64 e, u64 p)
{
  u64 r = 1;
  for (; e; e >>= 1, a = (u64)((u128)a * a % p))
    if (e & 1) r = (u64)((u128)r * a % p);
  return r;
}

static double centre(u64 a, u64 p)
{
  return a > p / 2 ? -(double)(p - a) : (double)a;
}

/* a root of 1 of order n, or its inverse */
static u64 root(int k, int dir, u64 n)
{
  u64 e = (prime[k] - 1) / n;
  return powi(gen[k], dir ? prime[k] - 1 - e : e, prime[k]);
}

static int is_prime(u64 n)
{
  u64 d;
  for (d = 3; d * d <= n; d += 2)
    if (n % d == 0) return 0;
  return n & 1;
}

/* The primes are the first three c 15 2^30 + 1 above 2^49.25, so that there
 * are transforms of any length 2^k, 3 2^k and 5 2^k up to 2^30 or so. */
static void primes_init(void)
{
  const u64 step = 15ULL << 30;
  u64 p = 669000000000000ULL / step * step + 1, g;
  int k;

  for (k = 0; k < 3; k++) {
    /* only the factors 2, 3 and 5 matter for the roots used here */
    do p += step; while (!is_prime(p));
    for (g = 2; powi(g, (p - 1) / 2, p) == 1 || powi(g, (p - 1) / 3, p) == 1
             || powi(g, (p - 1) / 5, p) == 1; g++);
    prime[k] = p;
    gen[k] = g;
    mods[k].p = (double)p;
    mods[k].pinv = 1 / (double)p;
    quarter[k][0] = centre(root(k, 0, 4), p);
    quarter[k][1] = centre(root(k, 1, 4), p);
  }
  inv0_1 = centre(powi(prime[0] % prime[1], prime[1] - 2, prime[1]), prime[1]);
  inv0_2 = centre(powi(prime[0] % prime[2], prime[2] - 2, prime[2]), prime[2]);
  inv1_2 = centre(powi(prime[1] % prime[2], prime[2] - 2, prime[2]), prime[2]);
}

/* w^0, w^1, ..., every stride-th place of t */
static void powers(double *t, long count, long stride, u64 w, int k)
{
  u64 x = 1;
  long j;
  for (j = 0; j < count; j++) {
    t[j * stride] = centre(x, prime[k]);
    x = (u64)((u128)x * w % prime[k]);
  }
}

/* ---- transforms of S columns side by side ----------------------------- */

/*
 * The forward transform leaves its output scrambled and the inverse takes it
 * like that, so nothing ever has to be put in order.  Each radix 4 step does
 * all of one level and then goes into the four quarters, which keeps the
 * work in the nearest cache.
 */
static void forward(vec *restrict x, int lg, int k)
{
  const struct mod m = mods[k];
  const double im = quarter[k][0];
  const double *w = tab[k][0][lg];
  long q = (1L << lg) / 4, j;
  int s;

  if (lg == 0) return;
  if (lg == 1) {
#pragma omp simd
    for (s = 0; s < S; s++) {
      double a = x[0][s], b = x[1][s];
      x[0][s] = red(a + b, m);
      x[1][s] = red(a - b, m);
    }
    return;
  }
  for (j = 0; j < q; j++, w += 3) {
    double *restrict x0 = x[j], *restrict x1 = x[j + q];
    double *restrict x2 = x[j + 2 * q], *restrict x3 = x[j + 3 * q];
    const double w1 = w[0], w2 = w[1], w3 = w[2];
#pragma omp simd
    for (s = 0; s < S; s++) {
      double a = x0[s] + x2[s], b = x0[s] - x2[s];
      double c = x1[s] + x3[s], d = mulm(x1[s] - x3[s], im, m);
      x0[s] = red(a + c, m);
      x1[s] = mulm(b + d, w1, m);
      x2[s] = mulm(a - c, w2, m);
      x3[s] = mulm(b - d, w3, m);
    }
  }
  if (lg > 2)
    for (j = 0; j < 4; j++) forward(x + j * q, lg - 2, k);
}

static void inverse(vec *restrict x, int lg, int k)
{
  const struct mod m = mods[k];
  const double im = quarter[k][1];
  const double *w = tab[k][1][lg];
  long q = (1L << lg) / 4, j;
  int s;

  if (lg == 0) return;
  if (lg == 1) {
#pragma omp simd
    for (s = 0; s < S; s++) {
      double a = x[0][s], b = x[1][s];
      x[0][s] = red(a + b, m);
      x[1][s] = red(a - b, m);
    }
    return;
  }
  if (lg > 2)
    for (j = 0; j < 4; j++) inverse(x + j * q, lg - 2, k);
  for (j = 0; j < q; j++, w += 3) {
    double *restrict x0 = x[j], *restrict x1 = x[j + q];
    double *restrict x2 = x[j + 2 * q], *restrict x3 = x[j + 3 * q];
    const double w1 = w[0], w2 = w[1], w3 = w[2];
#pragma omp simd
    for (s = 0; s < S; s++) {
      double y0 = red(x0[s], m), y1 = mulm(x1[s], w1, m);
      double y2 = mulm(x2[s], w2, m), y3 = mulm(x3[s], w3, m);
      double a = y0 + y2, b = y0 - y2;
      double c = y1 + y3, d = mulm(y1 - y3, im, m);
      x0[s] = a + c;
      x2[s] = a - c;
      x1[s] = b + d;
      x3[s] = b - d;
    }
  }
}

/* what plan() works out once for every length n = r 2^lg1 2^lg2 */
struct plan {
  long n, n1, n2;               /* n1 = r 2^lg1 rows of n2 = 2^lg2 */
  int r, lg1, lg2;
  long *freq;                   /* which frequency each output row holds */
  double *rtw[3][2];            /* twiddles of the radix r step */
  double cs[3][2][4];           /* its constants */
  vec *tw[3][2];                /* g^0 ... g^7, g = w^freq */
  double *twstep[3][2];         /* g^8 */
  double scale[3];              /* 1 / n */
  struct plan *next;
};

static struct plan *plans;

static void order(long *f, long len, int lg, long mul, long add)
{
  long j;
  if (lg == 0) { f[0] = add; return; }
  if (lg == 1) { f[0] = add; f[1] = add + mul; return; }
  for (j = 0; j < 4; j++)
    order(f + j * (len / 4), len / 4, lg - 2, mul * 4, add + j * mul);
}

static struct plan *plan_make(int r, int lg)
{
  struct plan *t = get(sizeof *t);
  int k, dir, i, s;
  long j;

  t->r = r;
  t->lg2 = (lg + (r > 1) + 1) / 2;
  if (t->lg2 > lg - 3) t->lg2 = lg - 3;
  t->lg1 = lg - t->lg2;
  if (t->lg2 > MAXLOG || t->lg1 > MAXLOG) die("transform too long");
  t->n1 = (long)r << t->lg1;
  t->n2 = 1L << t->lg2;
  t->n = t->n1 * t->n2;
  t->freq = get(t->n1 * sizeof *t->freq);
  for (i = 0; i < r; i++)
    order(t->freq + ((long)i << t->lg1), 1L << t->lg1, t->lg1, r, i);

  for (k = 0; k < 3; k++) {
    u64 p = prime[k];
    t->scale[k] = centre(powi(t->n % p, p - 2, p), p);
    for (dir = 0; dir < 2; dir++) {
      u64 w = root(k, dir, t->n), half = (p + 1) / 2;
      int lgs;
      for (lgs = 2; lgs <= (t->lg1 > t->lg2 ? t->lg1 : t->lg2); lgs++)
        if (!tab[k][dir][lgs]) {
          double *d = get((3L << lgs) / 4 * sizeof *d);
          u64 v = root(k, dir, 1ULL << lgs);
          for (i = 0; i < 3; i++)
            powers(d + i, (1L << lgs) / 4, 3, powi(v, i + 1, p), k);
          tab[k][dir][lgs] = d;
        }
      if (r > 1) {
        u64 v = root(k, dir, t->n1), c = root(k, dir, r);
        t->rtw[k][dir] = get(((r - 1L) << t->lg1) * sizeof(double));
        for (i = 1; i < r; i++)
          powers(t->rtw[k][dir] + i - 1, 1L << t->lg1, r - 1, powi(v, i, p),
                 k);
        /* (c^i + c^-i) / 2 and (c^i - c^-i) / 2 */
        for (i = 1; i <= r / 2; i++) {
          u64 a = powi(c, i, p), b = powi(c, r - i, p);
          t->cs[k][dir][2 * i - 2] =
            centre((u64)((u128)((a + b) % p) * half % p), p);
          t->cs[k][dir][2 * i - 1] =
            centre((u64)((u128)((a + p - b) % p) * half % p), p);
        }
      }
      t->tw[k][dir] = get(t->n1 * sizeof(vec));
      t->twstep[k][dir] = get(t->n1 * sizeof(double));
      for (j = 0; j < t->n1; j++) {
        u64 g = powi(w, t->freq[j], p), x = 1;
        for (s = 0; s < S; s++) {
          t->tw[k][dir][j][s] = centre(x, p);
          x = (u64)((u128)x * g % p);
        }
        t->twstep[k][dir][j] = centre(x, p);
      }
    }
  }
  return t;
}

/* the shortest length from n up, at least 64 */
static long good_length(long n, int *r, int *lg)
{
  static const int odd[3] = { 1, 5, 3 };
  long best = 0;
  int i;
  for (i = 0; i < 3; i++) {
    int l = 6;
    while ((long)odd[i] << l < n) l++;
    if (!best || (long)odd[i] << l < best) {
      best = (long)odd[i] << l;
      if (r) *r = odd[i];
      if (lg) *lg = l;
    }
  }
  return best;
}

static struct plan *plan(long n)
{
  struct plan *t;
  int r = 1, lg = 6;

  n = good_length(n, &r, &lg);
#pragma omp critical(plans)
  {
    for (t = plans; t && t->n != n; t = t->next);
    if (!t) {
      t = plan_make(r, lg);
      t->next = plans;
      plans = t;
    }
  }
  return t;
}

/* the radix 3 or 5 step of the columns, forward (dir 0) or inverse (1) */
static void radix_step(const struct plan *t, vec *restrict x, int k, int dir)
{
  const struct mod m = mods[k];
  const double *w = t->rtw[k][dir];
  const double *c = t->cs[k][dir];
  const int r = t->r;
  long q = 1L << t->lg1, j;
  int s, i;

  for (j = 0; j < q; j++, w += r - 1) {
    double y[5][S];
    if (dir) {
      for (i = 1; i < r; i++)
        for (s = 0; s < S; s++)
          y[i][s] = mulm(x[j + i * q][s], w[i - 1], m);
    } else {
      for (i = 1; i < r; i++)
        for (s = 0; s < S; s++)
          y[i][s] = x[j + i * q][s];
    }
    for (s = 0; s < S; s++) y[0][s] = red(x[j][s], m);
    if (r == 3) {
#pragma omp simd
      for (s = 0; s < S; s++) {
        double a = y[1][s] + y[2][s], b = y[1][s] - y[2][s];
        double u = y[0][s] + mulm(a, c[0], m), v = mulm(b, c[1], m);
        y[0][s] = red(y[0][s] + a, m);
        y[1][s] = u + v;
        y[2][s] = u - v;
      }
    } else {
#pragma omp simd
      for (s = 0; s < S; s++) {
        double a = y[1][s] + y[4][s], b = y[1][s] - y[4][s];
        double d = y[2][s] + y[3][s], e = y[2][s] - y[3][s];
        double u1 = y[0][s] + red(mulm(a, c[0], m) + mulm(d, c[2], m), m);
        double u2 = y[0][s] + red(mulm(a, c[2], m) + mulm(d, c[0], m), m);
        double v1 = red(mulm(b, c[1], m) + mulm(e, c[3], m), m);
        double v2 = red(mulm(b, c[3], m) - mulm(e, c[1], m), m);
        y[0][s] = red(y[0][s] + red(a + d, m), m);
        y[1][s] = u1 + v1;
        y[4][s] = u1 - v1;
        y[2][s] = u2 + v2;
        y[3][s] = u2 - v2;
      }
    }
    for (s = 0; s < S; s++) x[j][s] = y[0][s];
    if (dir) {
      for (i = 1; i < r; i++)
        for (s = 0; s < S; s++)
          x[j + i * q][s] = y[i][s];
    } else {
      for (i = 1; i < r; i++)
        for (s = 0; s < S; s++)
          x[j + i * q][s] = mulm(y[i][s], w[i - 1], m);
    }
  }
}

/* shares count things out among the threads of a team */
static void share(long count, long *from, long *to)
{
  long i = omp_get_thread_num(), n = omp_get_num_threads();
  *from = count / n * i + (count % n) * i / n;
  *to = count / n * (i + 1) + (count % n) * (i + 1) / n;
}

/* cur[j] = g^(8 c) for the g of each row, by repeated squaring */
static void start_twiddles(const struct plan *t, double *cur, long c, int k,
                           int dir)
{
  const struct mod m = mods[k];
  const double *step = t->twstep[k][dir];
  long j, bit = 1;

  while (bit <= c / 2) bit *= 2;
  for (j = 0; j < t->n1; j++) cur[j] = 1;
  if (c == 0) return;
  for (; bit; bit /= 2) {
#pragma omp simd
    for (j = 0; j < t->n1; j++) cur[j] = mulm(cur[j], cur[j], m);
    if (c & bit) {
#pragma omp simd
      for (j = 0; j < t->n1; j++) cur[j] = mulm(cur[j], step[j], m);
    }
  }
}

/* reads the limbs a, n1 rows of n2 with zeros after the end, and transforms
 * the columns into x */
static void columns_forward(const struct plan *t, double *x, const u64 *a,
                            long na, int k)
{
#pragma omp parallel
  {
    const struct mod m = mods[k];
    long n1 = t->n1, n2 = t->n2, c, c1, j;
    vec *buf = get(n1 * sizeof(vec));
    double *cur = get(n1 * sizeof *cur);
    int i, s;

    share(n2 / S, &c, &c1);
    if (c < c1) start_twiddles(t, cur, c, k, 0);
    for (; c < c1; c++) {
      for (j = 0; j < n1; j++) {
        long at = j * n2 + c * S;
        if (at + S <= na) {
          const u64 *restrict from = a + at;
#pragma omp simd
          for (s = 0; s < S; s++) {
            double hi = (double)(int32_t)(from[s] >> 30) * 1073741824.0;
            double lo = (double)(int32_t)(from[s] & 1073741823);
            buf[j][s] = red(hi, m) + lo;
          }
        } else {
          for (s = 0; s < S; s++) {
            u64 v = at + s < na ? a[at + s] : 0;
            buf[j][s] = red((double)(v >> 30) * 1073741824.0, m)
                      + (double)(v & 1073741823);
          }
        }
      }
      if (t->r > 1) radix_step(t, buf, k, 0);
      for (i = 0; i < t->r; i++)
        forward(buf + ((long)i << t->lg1), t->lg1, k);
      for (j = 0; j < n1; j++) {
        const double *restrict g = t->tw[k][0][j];
        double *restrict to = x + j * n2 + c * S;
        const double cj = cur[j];
#pragma omp simd
        for (s = 0; s < S; s++)
          to[s] = mulm(mulm(buf[j][s], cj, m), g[s], m);
      }
#pragma omp simd
      for (j = 0; j < n1; j++)
        cur[j] = mulm(cur[j], t->twstep[k][0][j], m);
    }
    free(buf);
    free(cur);
  }
}

static void columns_inverse(const struct plan *t, double *x, int k)
{
#pragma omp parallel
  {
    const struct mod m = mods[k];
    const double scale = t->scale[k];
    long n1 = t->n1, n2 = t->n2, c, c1, j;
    vec *buf = get(n1 * sizeof(vec));
    double *cur = get(n1 * sizeof *cur);
    int i, s;

    share(n2 / S, &c, &c1);
    if (c < c1) start_twiddles(t, cur, c, k, 1);
    for (; c < c1; c++) {
      for (j = 0; j < n1; j++) {
        const double *restrict g = t->tw[k][1][j];
        const double *restrict from = x + j * n2 + c * S;
        const double cj = cur[j];
#pragma omp simd
        for (s = 0; s < S; s++)
          buf[j][s] = mulm(mulm(from[s], cj, m), g[s], m);
      }
#pragma omp simd
      for (j = 0; j < n1; j++)
        cur[j] = mulm(cur[j], t->twstep[k][1][j], m);
      for (i = 0; i < t->r; i++)
        inverse(buf + ((long)i << t->lg1), t->lg1, k);
      if (t->r > 1) radix_step(t, buf, k, 1);
      for (j = 0; j < n1; j++) {
        double *restrict to = x + j * n2 + c * S;
#pragma omp simd
        for (s = 0; s < S; s++)
          to[s] = mulm(buf[j][s], scale, m);
      }
    }
    free(buf);
    free(cur);
  }
}

static void rows_load(vec *restrict buf, const double *restrict x, long n2)
{
  long j;
  int s, i;
  for (j = 0; j < n2; j += S)
    for (s = 0; s < S; s++)
      for (i = 0; i < S; i++)
        buf[j + i][s] = x[s * n2 + j + i];
}

/* transforms the rows of x and y, multiplies and goes back, into x; y may be
 * x itself for a square */
static void rows_multiply(const struct plan *t, double *x, const double *y,
                          int k)
{
#pragma omp parallel
  {
    const struct mod m = mods[k];
    long n2 = t->n2, g, g1, j;
    vec *bx = get(n2 * sizeof(vec));
    vec *by = y == x ? bx : get(n2 * sizeof(vec));
    int s, i;

    share(t->n1 / S, &g, &g1);
    for (; g < g1; g++) {
      double *to = x + g * S * n2;
      rows_load(bx, to, n2);
      forward(bx, t->lg2, k);
      if (y != x) {
        rows_load(by, y + g * S * n2, n2);
        forward(by, t->lg2, k);
      }
      for (j = 0; j < n2; j++) {
#pragma omp simd
        for (s = 0; s < S; s++)
          bx[j][s] = mulm(bx[j][s], by[j][s], m);
      }
      inverse(bx, t->lg2, k);
      for (j = 0; j < n2; j += S)
        for (s = 0; s < S; s++)
          for (i = 0; i < S; i++)
            to[s * n2 + j + i] = red(bx[j + i][s], m);
    }
    if (by != bx) free(by);
    free(bx);
  }
}

/*
 * Puts the three residues of each place together and carries.  Writes the
 * limbs from place skip up to place skip + count.  The carry out of the last
 * place, n - 1, goes round to place 0 if wrap is set (then skip is 0 and
 * count is n) and is 0 otherwise.
 */
static void carry(double *const x[3], long n, u64 *out, long skip, long count,
                  int wrap)
{
  enum { BLOCK = 512 };
  const u64 p0 = prime[0], p1 = prime[1];
  u64 (*left)[3] = NULL;
  int teams = 1, i;

#pragma omp parallel
  {
    const struct mod m1 = mods[1], m2 = mods[2];
    const double d0 = mods[0].p, d1 = m1.p, d2 = m2.p;
    double v0[BLOCK], v1[BLOCK], v2[BLOCK];
    u64 c0 = 0, c1 = 0;
    long from, to, at, j;

#pragma omp single
    {
      teams = omp_get_num_threads();
      left = get(teams * sizeof *left);
    }
    share(n, &from, &to);
    for (at = from; at < to; at += BLOCK) {
      long len = to - at < BLOCK ? to - at : BLOCK;
      const double *restrict x0 = x[0] + at, *restrict x1 = x[1] + at;
      const double *restrict x2 = x[2] + at;
#pragma omp simd
      for (j = 0; j < len; j++) {
        double a = red(x0[j], mods[0]), b, c;
        a += a < 0 ? d0 : 0;
        b = red(mulm(red(x1[j], m1) - a, inv0_1, m1), m1);
        b += b < 0 ? d1 : 0;
        c = mulm(red(x2[j], m2) - a, inv0_2, m2) - b;
        c = red(mulm(c, inv1_2, m2), m2);
        c += c < 0 ? d2 : 0;
        v0[j] = a;
        v1[j] = b;
        v2[j] = c;
      }
      for (j = 0; j < len; j++) {
        /* a + p0 (b + p1 c) in base B */
        u64 t0, t1, l0, l1, l2;
        t1 = divb((u128)p1 * (u64)v2[j] + (u64)v1[j], &t0);
        l1 = divb((u128)p0 * t0 + (u64)v0[j], &l0);
        l2 = divb((u128)p0 * t1 + l1, &l1);
        l0 += c0;
        if (l0 >= B) { l0 -= B; l1++; }
        l1 += c1;
        if (l1 >= B) { l1 -= B; l2++; }
        c0 = l1;
        c1 = l2;
        if (at + j >= skip && at + j < skip + count)
          out[at + j - skip] = l0;
      }
    }
    i = omp_get_thread_num();
    left[omp_get_thread_num()][0] = c0;
    left[omp_get_thread_num()][1] = c1;
    left[omp_get_thread_num()][2] = (u64)to;
  }
  for (i = 0; i < teams; i++) {
    u64 c[2];
    long at = (long)left[i][2], j;
    int over = 0;
    c[0] = left[i][0];
    c[1] = left[i][1];
    if (at == n) {
      if (!wrap || i < teams - 1) continue;
      at = 0;
    }
    for (j = 0; j < 2 || over; j++, at++) {
      u64 v = (j < 2 ? c[j] : 0) + over;
      if (at == n) {
        if (!wrap) break;
        at = 0;
      }
      if (at < skip) {
        /* below what is kept: a carry from here is far under the error */
        over = 0;
        continue;
      }
      if (at >= skip + count) break;
      v += out[at - skip];
      over = v >= B;
      out[at - skip] = over ? v - B : v;
    }
  }
  free(left);
}

/* out = limbs skip to skip + count of a b, modulo B^n - 1 if wrap is set */
static void transform_multiply(u64 *out, long skip, long count, const u64 *a,
                               long na, const u64 *b, long nb, long n,
                               int wrap)
{
  const struct plan *t = plan(n);
  double *x[3], *y = NULL;
  int k, square = a == b && na == nb;

  if (!square) y = get(t->n * sizeof *y);
  for (k = 0; k < 3; k++) {
    x[k] = get(t->n * sizeof *x[k]);
    columns_forward(t, x[k], a, na, k);
    if (!square) columns_forward(t, y, b, nb, k);
    rows_multiply(t, x[k], square ? x[k] : y, k);
    columns_inverse(t, x[k], k);
  }
  free(y);
  carry(x, t->n, out, skip, count, wrap);
  for (k = 0; k < 3; k++) free(x[k]);
}

/* ---- long numbers ----------------------------------------------------- */

/* d[0] B^e + d[1] B^(e+1) + ... + d[n-1] B^(e+n-1), never negative */
struct num {
  u64 *d;
  long n, e;
  u64 *mem;                     /* what to free */
  long size;                    /* limbs in mem, if it is counted in held */
};

#define SMALL 100               /* up to here products are done by hand */

static double memory;           /* bytes to stay within */
static long held;               /* limbs in all the long numbers there are */
static long shortest;           /* products are not cut below this */

/* The longest transform there is memory for now: a product takes four arrays
 * of doubles that long, and one of limbs to add up the pieces. */
static long longest(void)
{
  double room;
  long now;
#pragma omp atomic read
  now = held;
  room = (memory - 8 * (double)now) / 40;
  return room > (double)shortest ? (long)room : shortest;
}

static struct num num_new(long n, long e)
{
  struct num r;
  r.d = r.mem = get((n > 0 ? n : 1) * sizeof *r.d);
  r.n = n;
  r.e = e;
  r.size = n < 1 << 16 ? 0 : n;         /* little ones do not matter */
  if (r.size) {
#pragma omp atomic
    held += r.size;
  }
  return r;
}

static void num_free(struct num *a)
{
  if (a->mem && a->size) {
#pragma omp atomic
    held -= a->size;
  }
  free(a->mem);
  a->mem = a->d = NULL;
  a->n = 0;
}

static void num_trim(struct num *a)
{
  while (a->n > 0 && a->d[a->n - 1] == 0) a->n--;
}

static long top(struct num a) { return a.e + a.n; }

/* a without its limbs below B^low; it still uses a's memory */
static struct num num_cut(struct num a, long low)
{
  long c = low - a.e;
  if (c > a.n) c = a.n;
  if (c > 0) {
    a.d += c;
    a.n -= c;
    a.e += c;
  }
  return a;
}

/* the same for good, giving back the memory if that is much */
static void num_shrink(struct num *a, long low)
{
  struct num c = num_cut(*a, low), r;
  if (c.d - c.mem < c.n / 16 + 64) { *a = c; return; }
  r = num_new(c.n, c.e);
  memcpy(r.d, c.d, c.n * sizeof *r.d);
  num_free(a);
  *a = r;
}

static struct num num_int(u64 v)
{
  struct num r = num_new(2, 0);
  r.d[1] = v / B;
  r.d[0] = v % B;
  num_trim(&r);
  return r;
}

static void small_multiply(u64 *r, const u64 *a, long na, const u64 *b,
                           long nb)
{
  u128 acc = 0;
  long i, j;
  /* each column is at most SMALL products under 2^119.6 */
  for (i = 0; i < na + nb; i++) {
    long from = i < nb ? 0 : i - nb + 1, to = i < na ? i + 1 : na;
    u64 lo = 0, c0, c1, c2;
    for (j = from; j < to; j++) acc += (u128)a[j] * b[i - j];
    /* acc < 2^127 and B 2^64 is about 2^123.8: divide in two steps */
    c2 = (u64)(acc >> 64) / B;
    acc -= ((u128)(c2 * B)) << 64;
    c1 = divb(acc, &c0);
    lo = c0;
    r[i] = lo;
    acc = ((u128)c2 << 64) + c1;
  }
}

/* adds a b into r, leaving out what is below B^low or r */
static void multiply_into(struct num r, struct num a, struct num b, long low,
                          int first)
{
  long cuta, cutb, n, skip, count;
  struct num p;

  cuta = low - top(b) - 2;
  cutb = low - top(a) - 2;
  if (!(a.d == b.d && a.n == b.n) || cuta == cutb) {
    a = num_cut(a, cuta);
    b = num_cut(b, cutb);
  }
  if (a.n <= 0 || b.n <= 0) return;

  n = a.n + b.n;
  if (a.n > SMALL && b.n > SMALL && good_length(n, NULL, NULL) > longest()) {
    struct num hi, lo;
    if (a.n < b.n) { p = a; a = b; b = p; }
    hi = num_cut(a, a.e + a.n / 2);
    lo = a;
    lo.n = a.n / 2;
    multiply_into(r, hi, b, low, 0);
    multiply_into(r, lo, b, low, 0);
    return;
  }

  skip = r.e - (a.e + b.e);
  if (skip < 0) skip = 0;
  count = n - skip;
  if (count <= 0) return;
  if (first && a.e + b.e + skip == r.e && count <= r.n
      && a.n > SMALL && b.n > SMALL) {
    /* nothing there yet, no need to add */
    transform_multiply(r.d, skip, count, a.d, a.n, b.d, b.n, n, 0);
    return;
  }
  if (a.n <= SMALL || b.n <= SMALL) {
    p = num_new(n, a.e + b.e);
    if (a.n < b.n) small_multiply(p.d, a.d, a.n, b.d, b.n);
    else small_multiply(p.d, b.d, b.n, a.d, a.n);
    p.d += skip;
    p.n -= skip;
    p.e += skip;
  } else {
    p = num_new(count, a.e + b.e + skip);
    transform_multiply(p.d, skip, count, a.d, a.n, b.d, b.n, n, 0);
  }
  {
    u64 *to = r.d + (p.e - r.e), c = 0;
    long room = r.n - (p.e - r.e), i;
    for (i = 0; i < room && (i < p.n || c); i++) {
      u64 v = to[i] + (i < p.n ? p.d[i] : 0) + c;
      c = v >= B;
      to[i] = c ? v - B : v;
    }
  }
  num_free(&p);
}

/* a b, right to about B^low */
static struct num num_mul(struct num a, struct num b, long low)
{
  struct num r;
  long e = a.e + b.e, t = top(a) + top(b);
  if (e < low - 1) e = low - 1;
  if (t <= e || a.n <= 0 || b.n <= 0) return num_new(0, low);
  r = num_new(t - e, e);
  memset(r.d, 0, r.n * sizeof *r.d);
  multiply_into(r, a, b, low, 1);
  num_trim(&r);
  return r;
}

/* a b to w limbs */
static struct num num_mulw(struct num a, struct num b, long w)
{
  return num_mul(a, b, top(a) + top(b) - w - 1);
}

/* a *= m in place, for m < 2^60; a must have room for one more limb */
static void num_scale(struct num *a, u64 m)
{
  u64 c = 0;
  long i;
  for (i = 0; i < a->n; i++)
    c = divb((u128)a->d[i] * m + c, &a->d[i]);
  if (c) a->d[a->n++] = c;
}

static struct num num_times(struct num a, u64 m, long low)
{
  struct num r;
  a = num_cut(a, low);
  r = num_new(a.n + 1, a.e);
  memcpy(r.d, a.d, a.n * sizeof *r.d);
  r.n = a.n;
  num_scale(&r, m);
  return r;
}

static void num_halve(struct num *a)
{
  u64 odd = 0;
  long i;
  for (i = a->n; i-- > 0;) {
    u64 v = a->d[i];
    a->d[i] = v / 2 + odd * (B / 2);
    odd = v & 1;
  }
  num_trim(a);
}

/* a + b, or |a - b| with *neg telling whether a < b, down to B^low */
static struct num num_add(struct num a, struct num b, int sub, int *neg,
                          long low)
{
  struct num r;
  long e = a.n && (!b.n || a.e < b.e) ? a.e : b.e, t, i;
  u64 c = 0;

  if (e < low) e = low;
  t = top(a) > top(b) ? top(a) : top(b);
  if (t < e) t = e;
  r = num_new(t - e + 1, e);
  for (i = 0; i < r.n; i++) {
    long ia = e + i - a.e, ib = e + i - b.e;
    u64 x = ia >= 0 && ia < a.n ? a.d[ia] : 0;
    u64 y = ib >= 0 && ib < b.n ? b.d[ib] : 0, v;
    if (sub) {
      v = x - y - c;
      c = x < y + c;
      if (c) v += B;
    } else {
      v = x + y + c;
      c = v >= B;
      if (c) v -= B;
    }
    r.d[i] = v;
  }
  if (sub && c) {
    c = 1;
    for (i = 0; i < r.n; i++) {
      u64 v = B - 1 - r.d[i] + c;
      c = v == B;
      r.d[i] = c ? 0 : v;
    }
    c = 1;
  }
  if (neg) *neg = sub && c;
  num_trim(&r);
  return r;
}

/* a = a + b or a - b, down to B^low; frees b */
static void num_step(struct num *a, struct num *b, int sub, long low)
{
  struct num r = num_add(*a, *b, sub, NULL, low);
  num_free(a);
  num_free(b);
  *a = r;
}

/*
 * |c - m a b| and its sign, when it is known to be under B^high.  Then it is
 * enough to have a b modulo B^n - 1 for an n that only just holds it, which
 * takes a shorter transform than the product would.
 */
static struct num num_differ(struct num c, struct num a, struct num b, u64 m,
                             long high, long low, int *neg)
{
  struct num p, r;
  long e = a.e + b.e, n = good_length(high - e + 2, NULL, NULL), i, at;

  if (a.n < b.n) { p = a; a = b; b = p; }
  if (b.n <= SMALL || n >= good_length(a.n + b.n, NULL, NULL) || a.n > n
      || c.e < e || n > longest()) {
    p = num_mul(a, b, low - 1);
    if (m > 1) { r = num_times(p, m, low - 1); num_free(&p); p = r; }
    r = num_add(c, p, 1, neg, low);
    num_free(&p);
    return r;
  }

  r = num_new(n + 1, e);
  transform_multiply(r.d, 0, n, a.d, a.n, b.d, b.n, n, 1);
  r.n = n;
  if (m > 1) {
    u64 over;
    num_scale(&r, m);
    over = r.n > n ? r.d[n] : 0;
    r.n = n;
    for (i = 0; over; i = (i + 1) % n) {
      over += r.d[i];
      r.d[i] = over % B;
      over /= B;
    }
  }
  /* r - c modulo B^n - 1, one stretch of c after the other */
  {
    u64 borrow = 0;
    long len = c.n;
    at = (c.e - e) % n;
    for (i = 0; i < len || borrow; i++) {
      u64 y = (i < len ? c.d[i] : 0) + borrow;
      borrow = r.d[at] < y;
      r.d[at] = r.d[at] - y + (borrow ? B : 0);
      if (++at == n) at = 0;
    }
  }
  *neg = r.d[n - 1] == 0;               /* m a b > c */
  if (!*neg)
    for (i = 0; i < n; i++) r.d[i] = B - 1 - r.d[i];
  num_trim(&r);
  num_shrink(&r, low);
  return r;
}

/* ---- Newton's iteration ----------------------------------------------- */

/* how many limbs must be right before the step that gets c of them right */
static long before(long c) { return (c + 2) / 2; }

/* v, between 0 and 10, to about 16 digits */
static struct num num_double(double v)
{
  struct num r = num_new(2, -1);
  r.d[1] = (u64)v;
  r.d[0] = (u64)((v - (double)r.d[1]) * 1e15) * 1000;
  num_trim(&r);
  return r;
}

/* 1 / sqrt(a) with c limbs right after the point */
static struct num inverse_root(u64 a, long c)
{
  struct num x, d, y, one;
  long have = before(c), low = -(c + 2);
  int neg, rounds = 1;

  if (c <= 3) {
    x = num_double(1 / sqrt((double)a));
    have = 0;
    rounds = 3;
  } else {
    x = inverse_root(a, have);
  }
  one = num_int(1);
  while (rounds--) {
    /* x += x (1 - a x^2) / 2 */
    d = num_differ(one, x, x, a, 1 - have, low, &neg);
    y = num_mul(x, d, low);
    num_free(&d);
    num_halve(&y);
    num_step(&x, &y, neg, low);
  }
  num_free(&one);
  return x;
}

/* sqrt(a) with c limbs right after the point */
static struct num square_root(u64 a, long c)
{
  struct num x, s, d, y, whole;
  long have = c < 5 ? c : before(c), low = -(c + 2);
  int neg;

  /* s = a x, s += x (a - s^2) / 2 */
  x = inverse_root(a, have);
  s = num_times(x, a, low);
  whole = num_int(a);
  d = num_differ(whole, s, s, 1, 2 - have, low, &neg);
  num_free(&whole);
  y = num_mul(x, d, low);
  num_free(&d);
  num_free(&x);
  num_halve(&y);
  num_step(&s, &y, neg, low);
  return s;
}

/* 1 / t with c limbs right after the point, for t from 0.1 to 1 */
static struct num reciprocal(struct num t, long c)
{
  struct num x, d, y, one;
  long have = before(c), low = -(c + 2);
  int neg, rounds = 1;

  t = num_cut(t, low);
  if (c <= 3) {
    double v = (double)t.d[t.n - 1] / 1e18;
    if (t.n > 1) v += (double)t.d[t.n - 2] / 1e36;
    x = num_double(1 / v);
    have = 0;
    rounds = 3;
  } else {
    x = reciprocal(t, have);
  }
  one = num_int(1);
  while (rounds--) {
    /* x += x (1 - t x) */
    d = num_differ(one, t, x, 1, 1 - have, low, &neg);
    y = num_mul(x, d, low);
    num_free(&d);
    num_step(&x, &y, neg, low);
  }
  num_free(&one);
  return x;
}

/* a / t with c limbs right after the point, a / t under 10; frees both */
static struct num divide(struct num *a, struct num *t, long c)
{
  struct num x, q, d, y;
  long have = c < 5 ? c : before(c), low = -(c + 2);
  int neg;

  /* q = a x, q += x (a - t q) */
  x = reciprocal(*t, have);
  q = num_mul(num_cut(*a, -(have + 2)), x, -(have + 2));
  d = num_differ(*a, *t, q, 1, 2 - have, low, &neg);
  num_free(a);
  num_free(t);
  y = num_mul(x, d, low);
  num_free(&d);
  num_free(&x);
  num_step(&q, &y, neg, low);
  return q;
}

/* ---- pi --------------------------------------------------------------- */

/*
 * Chudnovsky: 1 / pi = 12 / 640320^(3/2) sum (-1)^k (6k)! (A + C k)
 *                                       / ((3k)! k!^3 640320^(3k))
 *
 * For the terms from a up to b, with p(k) = (6k-5)(2k-1)(6k-1) and
 * q(k) = k^3 640320^3 / 24, P and Q are the products of p and q, and T / Q is
 * the sum, counted as starting with a plus sign and with P / Q = 1 before a.
 */
#define CHUD_A 13591409ULL
#define CHUD_C 545140134ULL
#define DIGITS_PER_TERM 14.181647462725477

struct split { struct num p, q, t; };

enum { LEAF = 12, JOBS = 64, GROVE = 5000000 };

static struct split split_leaf(long a, long b)
{
  struct split r;
  long k;

  r.p = num_int(1);
  r.q = num_int(1);
  r.t = num_int(0);
  {
    struct num *v[3];
    int i;
    v[0] = &r.p; v[1] = &r.q; v[2] = &r.t;
    for (i = 0; i < 3; i++) {
      struct num w = num_new(LEAF * 3 + 8, 0);
      w.n = v[i]->n;
      memcpy(w.d, v[i]->d, w.n * sizeof *w.d);
      num_free(v[i]);
      *v[i] = w;
    }
  }
  for (k = a; k < b; k++) {
    u64 u = (u64)k, q1, q2, q3, c = 0;
    struct num last;
    u64 lastmem[LEAF * 3 + 8];
    long i;
    int minus = (k - a) & 1;

    if (k == 0) {
      r.t.d[0] = CHUD_A;
      r.t.n = 1;
      continue;
    }
    q1 = u * u;
    q2 = u * 640320;
    q3 = 640320ULL * 640320 / 24;
    num_scale(&r.p, (6 * u - 5) * (2 * u - 1));
    num_scale(&r.p, 6 * u - 1);
    num_scale(&r.q, q1);
    num_scale(&r.q, q2);
    num_scale(&r.q, q3);
    num_scale(&r.t, q1);
    num_scale(&r.t, q2);
    num_scale(&r.t, q3);
    last.d = lastmem;
    last.n = r.p.n;
    last.e = 0;
    memcpy(last.d, r.p.d, last.n * sizeof *last.d);
    num_scale(&last, CHUD_A + CHUD_C * u);
    while (r.t.n < last.n) r.t.d[r.t.n++] = 0;
    for (i = 0; i < r.t.n; i++) {
      u64 y = (i < last.n ? last.d[i] : 0) + c;
      if (minus) {
        c = r.t.d[i] < y;
        r.t.d[i] = r.t.d[i] - y + (c ? B : 0);
      } else {
        r.t.d[i] += y;
        c = r.t.d[i] >= B;
        if (c) r.t.d[i] -= B;
      }
    }
    if (c) r.t.d[r.t.n++] = 1;          /* only after adding */
    num_trim(&r.t);
  }
  return r;
}

/* how many limbs of P, Q and T are wanted; no P if p is 0 */
struct want { long p, q, t; };

/* What is wanted of the two halves, the first of them n terms long. The later
 * terms are smaller by all the factors before, so fewer limbs of them count. */
static void want_halves(struct want w, long n, struct want *x, struct want *y)
{
  long t = w.t - (long)((double)n * DIGITS_PER_TERM / LIMB) + 2;
  if (t < 2) t = 2;
  x->p = t > w.p ? t : w.p;
  y->p = w.p;
  x->q = y->q = w.q > w.t ? w.q : w.t;
  x->t = w.t;
  y->t = t;
}

/* puts the first n terms, x, and the ones after them, y, together */
static struct split split_join(struct split x, struct split y, struct want w,
                               long n)
{
  struct split r;
  struct num t1, t2;
  struct want wx, wy;

  want_halves(w, n, &wx, &wy);
  memset(&r, 0, sizeof r);
  if (w.p) r.p = num_mulw(x.p, y.p, w.p);
  num_free(&y.p);
  t2 = num_mulw(x.p, y.t, wy.t);
  num_free(&x.p);
  num_free(&y.t);
  r.q = num_mulw(x.q, y.q, w.q);
  num_free(&x.q);
  t1 = num_mulw(x.t, y.q, w.t);
  num_free(&x.t);
  num_free(&y.q);
  r.t = num_add(t1, t2, n & 1, NULL, top(t1) - w.t - 1);
  num_free(&t1);
  num_free(&t2);
  return r;
}

static struct split split(long a, long b, struct want w)
{
  struct want wx, wy;
  struct split x, y;
  long n = (b - a) / 2;

  if (b - a <= LEAF) return split_leaf(a, b);
  want_halves(w, n, &wx, &wy);
  x = split(a, a + n, wx);
  y = split(a + n, b, wy);
  return split_join(x, y, w, n);
}

/*
 * A long stretch is halved a few times.  The small stretches that makes are
 * done one on each core; the products that join them are long enough for all
 * cores to work on one together.
 */
struct job { long a, b; struct want w; struct split done; };

static void jobs_list(long a, long b, struct want w, int level,
                      struct job **next)
{
  struct want wx, wy;
  long n = (b - a) / 2;

  if (level == 0) {
    (*next)->a = a;
    (*next)->b = b;
    (*next)->w = w;
    (*next)++;
    return;
  }
  want_halves(w, n, &wx, &wy);
  jobs_list(a, a + n, wx, level - 1, next);
  jobs_list(a + n, b, wy, level - 1, next);
}

static struct split jobs_join(long a, long b, struct want w, int level,
                              struct job **next)
{
  struct want wx, wy;
  struct split x, y;
  long n = (b - a) / 2;

  if (level == 0) return (*next)++->done;
  want_halves(w, n, &wx, &wy);
  x = jobs_join(a, a + n, wx, level - 1, next);
  y = jobs_join(a + n, b, wy, level - 1, next);
  return split_join(x, y, w, n);
}

static struct split split_wide(long a, long b, struct want w)
{
  struct job jobs[JOBS], *next = jobs;
  int level = 0, count, i;

  if (b - a > GROVE) {
    struct want wx, wy;
    struct split x, y;
    long n = (b - a) / 2;
    want_halves(w, n, &wx, &wy);
    x = split_wide(a, a + n, wx);
    y = split_wide(a + n, b, wy);
    return split_join(x, y, w, n);
  }
  while (1 << level < JOBS && (b - a) >> level > 2000) level++;
  jobs_list(a, b, w, level, &next);
  count = (int)(next - jobs);
#pragma omp parallel for schedule(dynamic, 1)
  for (i = 0; i < count; i++)
    jobs[i].done = split(jobs[i].a, jobs[i].b, jobs[i].w);
#ifdef __GLIBC__
  malloc_trim(0);               /* what the threads kept for themselves */
#endif
  next = jobs;
  return jobs_join(a, b, w, level, &next);
}

static struct num make_pi(long c)
{
  long terms = (long)((double)c * LIMB / DIGITS_PER_TERM) + 3, up;
  struct want w = { 0, c + 3, c + 3 };
  struct split s = split_wide(0, terms, w);
  struct num root, a;
  u64 ten = 1, v;

  /* pi = 426880 sqrt(10005) Q / T, with T brought to between 0.1 and 1 */
  root = square_root(10005, c + 1);
  num_free(&s.p);
  up = top(s.t);
  a = num_mulw(s.q, root, c + 3);
  num_free(&s.q);
  num_free(&root);
  for (v = s.t.d[s.t.n - 1]; v < B / 10; v *= 10) ten *= 10;
  root = num_times(a, 426880, a.e);
  num_free(&a);
  a = num_times(root, ten, root.e);
  num_free(&root);
  num_scale(&s.t, ten);
  a.e -= up;
  s.t.e -= up;
  return divide(&a, &s.t, c);
}

/* ---- the program ------------------------------------------------------ */

static struct num make_phi(long c)
{
  struct num s = square_root(5, c), one = num_int(1);
  num_step(&s, &one, 0, s.e);
  num_halve(&s);
  return s;
}

static struct num make_sqrt26(long c)
{
  return square_root(26, c);
}

static const struct function {
  const char *name;
  struct num (*make)(long c);
  int live;             /* how many numbers of full length it holds at once */
} functions[] = {
  { "pi", make_pi, 5 },
  { "phi", make_phi, 3 },
  { "sqrt26", make_sqrt26, 3 },
};

/* Each of them has one digit, one limb, before the point. */
static void write_digits(struct num x, u64 digits)
{
  static char out[1 << 16];
  size_t len = 0;
  long i;

  if (top(x) != 1 || x.d[x.n - 1] > 9) die("this should not happen");
  out[len++] = (char)('0' + x.d[x.n - 1]);
  digits--;
  for (i = x.n - 2; digits; i--) {
    char limb[LIMB];
    u64 v = x.d[i];
    int j, want = digits < LIMB ? (int)digits : LIMB;
    for (j = LIMB; j-- > 0; v /= 10) limb[j] = (char)('0' + v % 10);
    if (len + LIMB + 1 > sizeof out) {
      if (fwrite(out, 1, len, stdout) != len) goto fail;
      len = 0;
    }
    memcpy(out + len, limb, want);
    len += want;
    digits -= want;
  }
  out[len++] = '\n';
  if (fwrite(out, 1, len, stdout) == len && !fflush(stdout)) return;
fail:
  perror("digits: write");
  exit(1);
}

static void usage(FILE *to)
{
  fprintf(to,
          "usage: digits [-n digits] [-f pi | phi | sqrt26]\n"
          "  -n digits   how many digits to write, from 1 to 2^32 (default 32)\n"
          "  -f function pi, phi (the golden ratio) or sqrt26 (default pi)\n"
          "  -h          show this\n"
          "The digits before the decimal point count, the point is not written\n"
          "and the last digit is not rounded.\n");
}

static int parse_digits(const char *s, u64 *n)
{
  int power = !strncmp(s, "2^", 2);
  unsigned long long v;
  char *end;

  if (power) s += 2;
  if (*s < '0' || *s > '9') return -1;
  errno = 0;
  v = strtoull(s, &end, 10);
  if (*end || errno || (power && v > 32)) return -1;
  if (power) v = 1ULL << v;
  if (v < 1 || v > MAXDIGITS) return -1;
  *n = v;
  return 0;
}

int main(int argc, char **argv)
{
  const struct function *f = functions;
  const size_t nf = sizeof functions / sizeof *functions;
  u64 digits = 32;
  struct num x;
  long c;
  size_t i;
  int opt;

  while ((opt = getopt(argc, argv, "n:f:h")) != -1) {
    switch (opt) {
    case 'n':
      if (parse_digits(optarg, &digits)) {
        fprintf(stderr, "digits: -n takes a number from 1 to 2^32\n");
        return 2;
      }
      break;
    case 'f':
      for (i = 0; i < nf && strcmp(optarg, functions[i].name); i++);
      if (i == nf) {
        fprintf(stderr, "digits: -f takes pi, phi or sqrt26\n");
        return 2;
      }
      f = &functions[i];
      break;
    case 'h':
      usage(stdout);
      return 0;
    default:
      usage(stderr);
      return 2;
    }
  }
  if (optind < argc) {
    usage(stderr);
    return 2;
  }

  primes_init();
  c = (long)((digits - 1 + LIMB - 1) / LIMB) + 3;

  memory = (double)sysconf(_SC_PHYS_PAGES) * (double)sysconf(_SC_PAGESIZE);
#ifdef MEMORY
  memory = MEMORY;              /* to try out the cutting in pieces */
#endif
  memory *= 0.85;
  shortest = c / 32 > 1L << 14 ? c / 32 : 1L << 14;
  if (memory < 8 * (double)f->live * (double)c)
    fprintf(stderr, "digits: this may need more memory than there is\n");

  x = f->make(c);
  write_digits(x, digits);
  num_free(&x);
  return 0;
}
