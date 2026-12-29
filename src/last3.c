/*
 * last3 - test the last three known minimal primes in base 21
 *
 *   1.  A^1631 6FK      1634 digits, that is A 1631 times and then 6FK
 *   2.  4 0^47333 9G    47336 digits
 *   3.  C F^479147 0K   479150 digits
 *
 * usage: last3 [-a base] [-t threads] [1 | 2 | 3 | 'digits']...
 *        last3 -c
 *
 * With no number it does all three, the shortest first.  Anything else is
 * read as a base 21 number with one run in it, written as above, so
 * last3 'G 0^500 FK' tests a member of the family G{0}FK.
 * -c checks the program on short numbers whose answers are known.
 *
 * The test is the strong probable prime test (Miller-Rabin) to one base, 5
 * unless -a says otherwise.  "composite" is certain, barring a hardware
 * fault.  "probable prime" is not a proof, but for a number this long that
 * was not built to fool the test there is no realistic doubt.
 *
 * How it goes fast enough, with N the number and n the length of its tail:
 *
 *  - A number with one run is N = (k 21^n + c) / d with k, c and d small.
 *    The work is done modulo M = d N = k 21^n + c.
 *  - Numbers are kept in base B = 21^4, so M = K B^q + c with K small.  Then
 *    K (H B^q + L) = K L - c H modulo M: the top half of a square folds onto
 *    the bottom half with no division, at the price of a factor K.  The
 *    values are stored divided by K, which makes that factor come out even.
 *  - Squares are floating point FFTs.  Digit j is first turned by the angle
 *    pi j / 2L, which makes a transform of length L give the low half of the
 *    square in its real parts and the high half in its imaginary parts.
 *  - Every digit of a square must come out close to a whole number.  The
 *    largest distance seen is printed, and the run stops if it gets near 1/2.
 *
 * Long runs save their place in last3-*.save about once a minute and when
 * stopped with ctrl-c.  The same command goes on from there.
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <math.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#ifdef _OPENMP
#include <omp.h>
#endif

#define B    194481             /* 21^4, one digit of the working numbers */
#define PAD  16                 /* zeros kept either side of the arrays */
#define STRIP 256               /* how many columns or digits at a time */
#define PI   3.14159265358979323846

static const char DIGITS[] = "0123456789ABCDEFGHIJK";
static const char *last3[3] = { "A^1631 6FK", "4 0^47333 9G", "C F^479147 0K" };

static volatile sig_atomic_t stop;

static void on_signal(int sig) { (void)sig; stop = 1; }

static void die(const char *msg)
{
  fprintf(stderr, "last3: %s\n", msg);
  exit(2);
}

static void *get(size_t count, size_t size)
{
  void *p;
  size_t bytes = (count * size + 63) / 64 * 64;
  if (posix_memalign(&p, 64, bytes)) die("out of memory");
  memset(p, 0, bytes);
  return p;
}

static double now(void)
{
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + t.tv_nsec * 1e-9;
}

/* ---- the number ------------------------------------------------------- */

struct number {
  char name[64];
  long len;                   /* digits in base 21 */
  unsigned char *dig;         /* the digits, lowest first */
  long n;                     /* N = (k 21^n + c) / d */
  int64_t k, c, d;
  uint64_t *e;                /* N - 1 in binary */
  long bits;
  int twos;                   /* how many times 2 divides N - 1 */
};

static int64_t gcd(int64_t a, int64_t b)
{
  while (b) { int64_t t = a % b; a = b; b = t; }
  return a < 0 ? -a : a;
}

static int digit(int ch)
{
  const char *p = ch ? strchr(DIGITS, toupper(ch)) : NULL;
  return p ? (int)(p - DIGITS) : -1;
}

/* Reads "4 0^47333 9G" into head 4, run 0, times 47333, tail 9G. */
static void number_read(struct number *u, const char *s)
{
  int64_t head = 0, tail = 0, tailpow = 1, g;
  int run = -1, nhead = 0, ntail = 0, v;
  long times = 0, i, j;
  unsigned char hd[8], tl[8];

  memset(u, 0, sizeof *u);
  if (strlen(s) >= sizeof u->name) die("number too long to read");
  strcpy(u->name, s);
  while (*s) {
    if (isspace((unsigned char)*s)) { s++; continue; }
    if ((v = digit((unsigned char)*s++)) < 0) die("not a base 21 number");
    if (*s == '^') {
      char *end;
      if (run >= 0) die("only one run is allowed");
      run = v;
      times = strtol(s + 1, &end, 10);
      if (end == s + 1 || times < 1 || times > 100000000)
        die("bad run length");
      s = end;
    } else if (run < 0) {
      if (nhead == 3) die("too many digits before the run");
      hd[nhead++] = v;
      head = head * 21 + v;
    } else {
      if (ntail == 3) die("too many digits after the run");
      tl[ntail++] = v;
      tail = tail * 21 + v;
      tailpow *= 21;
    }
  }
  if (run < 0) die("no run in the number, write it like 'G 0^500 FK'");
  if (nhead ? hd[0] == 0 : run == 0) die("the number starts with 0");

  u->len = nhead + times + ntail;
  if (u->len < 40) die("too short, this needs at least 40 digits");
  u->dig = get(u->len + PAD, 1);
  j = 0;
  for (i = ntail; i-- > 0;) u->dig[j++] = tl[i];
  for (i = 0; i < times; i++) u->dig[j++] = run;
  for (i = nhead; i-- > 0;) u->dig[j++] = hd[i];

  u->n = times + ntail;
  u->k = 20 * head + run;
  u->c = 20 * tail - run * tailpow;
  u->d = 20;
  g = gcd(gcd(u->k, u->c), u->d);
  u->k /= g;
  u->c /= g;
  u->d /= g;
}

/* Works out N - 1 in binary.  Returns 0 if N is even. */
static int number_exponent(struct number *u)
{
  long i, j, used = 0, words = (long)(u->len * 4.3924 / 64) + 2;
  uint64_t *e = u->e = get(words, sizeof *e);

  for (i = u->len; i > 0;) {
    uint64_t mul = 1, add = 0;
    for (j = 0; j < 13 && i > 0; j++) {
      mul *= 21;
      add = add * 21 + u->dig[--i];
    }
    for (j = 0; j < used; j++) {
      unsigned __int128 t = (unsigned __int128)e[j] * mul + add;
      e[j] = (uint64_t)t;
      add = (uint64_t)(t >> 64);
    }
    if (add) e[used++] = add;
  }
  if (!(e[0] & 1)) return 0;
  e[0] -= 1;
  u->bits = used * 64;
  while (!(e[(u->bits - 1) / 64] >> ((u->bits - 1) % 64) & 1)) u->bits--;
  u->twos = 0;
  while (!(e[u->twos / 64] >> (u->twos % 64) & 1)) u->twos++;
  return 1;
}

static void number_free(struct number *u)
{
  free(u->dig);
  free(u->e);
}

/* ---- the FFT ---------------------------------------------------------- */

/*
 * One radix 4 step works on four points s apart and uses the twiddles t^j,
 * t^2j, t^3j for j < s, t = exp(-2 pi i / 4s).  The forward steps leave the
 * points in a scrambled order and the inverse steps undo them one by one, so
 * nothing ever has to be put in order.
 */
struct twiddle { double *r1, *i1, *r2, *i2, *r3, *i3; };

static struct twiddle twiddles(long s)
{
  struct twiddle t;
  double **p[6] = { &t.r1, &t.i1, &t.r2, &t.i2, &t.r3, &t.i3 };
  long j, m;
  for (m = 0; m < 3; m++) {
    *p[2 * m] = get(s, sizeof(double));
    *p[2 * m + 1] = get(s, sizeof(double));
    for (j = 0; j < s; j++) {
      double a = -2 * PI * (double)((m + 1) * j) / (4.0 * s);
      (*p[2 * m])[j] = cos(a);
      (*p[2 * m + 1])[j] = sin(a);
    }
  }
  return t;
}

static void twiddles_free(struct twiddle *t)
{
  free(t->r1); free(t->i1); free(t->r2);
  free(t->i2); free(t->r3); free(t->i3);
}

static inline void forward4(double *restrict re, double *restrict im, long s,
              const struct twiddle *t, long tj, long count)
{
  double *restrict r0 = re, *restrict r1 = re + s;
  double *restrict r2 = re + 2 * s, *restrict r3 = re + 3 * s;
  double *restrict i0 = im, *restrict i1 = im + s;
  double *restrict i2 = im + 2 * s, *restrict i3 = im + 3 * s;
  const double *restrict c1 = t->r1 + tj, *restrict s1 = t->i1 + tj;
  const double *restrict c2 = t->r2 + tj, *restrict s2 = t->i2 + tj;
  const double *restrict c3 = t->r3 + tj, *restrict s3 = t->i3 + tj;
  long j;
#pragma omp simd
  for (j = 0; j < count; j++) {
    double ar = r0[j] + r2[j], ai = i0[j] + i2[j];
    double br = r0[j] - r2[j], bi = i0[j] - i2[j];
    double cr = r1[j] + r3[j], ci = i1[j] + i3[j];
    double dr = i1[j] - i3[j], di = r3[j] - r1[j];  /* times -i */
    double xr = br + dr, xi = bi + di;
    double yr = ar - cr, yi = ai - ci;
    double zr = br - dr, zi = bi - di;
    r0[j] = ar + cr;
    i0[j] = ai + ci;
    r1[j] = xr * c1[j] - xi * s1[j];
    i1[j] = xr * s1[j] + xi * c1[j];
    r2[j] = yr * c2[j] - yi * s2[j];
    i2[j] = yr * s2[j] + yi * c2[j];
    r3[j] = zr * c3[j] - zi * s3[j];
    i3[j] = zr * s3[j] + zi * c3[j];
  }
}

static inline void inverse4(double *restrict re, double *restrict im, long s,
              const struct twiddle *t, long tj, long count)
{
  double *restrict r0 = re, *restrict r1 = re + s;
  double *restrict r2 = re + 2 * s, *restrict r3 = re + 3 * s;
  double *restrict i0 = im, *restrict i1 = im + s;
  double *restrict i2 = im + 2 * s, *restrict i3 = im + 3 * s;
  const double *restrict c1 = t->r1 + tj, *restrict s1 = t->i1 + tj;
  const double *restrict c2 = t->r2 + tj, *restrict s2 = t->i2 + tj;
  const double *restrict c3 = t->r3 + tj, *restrict s3 = t->i3 + tj;
  long j;
#pragma omp simd
  for (j = 0; j < count; j++) {
    double xr = r1[j] * c1[j] + i1[j] * s1[j];
    double xi = i1[j] * c1[j] - r1[j] * s1[j];
    double yr = r2[j] * c2[j] + i2[j] * s2[j];
    double yi = i2[j] * c2[j] - r2[j] * s2[j];
    double zr = r3[j] * c3[j] + i3[j] * s3[j];
    double zi = i3[j] * c3[j] - r3[j] * s3[j];
    double ar = r0[j] + yr, ai = i0[j] + yi;
    double cr = r0[j] - yr, ci = i0[j] - yi;
    double br = xr + zr, bi = xi + zi;
    double dr = zi - xi, di = xr - zr;              /* times i */
    r0[j] = ar + br;
    i0[j] = ai + bi;
    r2[j] = ar - br;
    i2[j] = ai - bi;
    r1[j] = cr + dr;
    i1[j] = ci + di;
    r3[j] = cr - dr;
    i3[j] = ci - di;
  }
}

/* The last 4 points of a transform, squared, and back again. */
static inline void square4(double *restrict re, double *restrict im)
{
  double ar = re[0] + re[2], ai = im[0] + im[2];
  double br = re[0] - re[2], bi = im[0] - im[2];
  double cr = re[1] + re[3], ci = im[1] + im[3];
  double dr = im[1] - im[3], di = re[3] - re[1];
  double r[4], i[4], pr[4], pi[4];
  int m;
  r[0] = ar + cr; i[0] = ai + ci;
  r[1] = br + dr; i[1] = bi + di;
  r[2] = ar - cr; i[2] = ai - ci;
  r[3] = br - dr; i[3] = bi - di;
  for (m = 0; m < 4; m++) {
    pr[m] = (r[m] - i[m]) * (r[m] + i[m]);
    pi[m] = 2 * r[m] * i[m];
  }
  ar = pr[0] + pr[2]; ai = pi[0] + pi[2];
  cr = pr[0] - pr[2]; ci = pi[0] - pi[2];
  br = pr[1] + pr[3]; bi = pi[1] + pi[3];
  dr = pi[3] - pi[1]; di = pr[1] - pr[3];
  re[0] = ar + br; im[0] = ai + bi;
  re[2] = ar - br; im[2] = ai - bi;
  re[1] = cr + dr; im[1] = ci + di;
  re[3] = cr - dr; im[3] = ci - di;
}

#define H 0.70710678118654752440        /* cos(pi / 4) */

/*
 * The last 8 points: one radix 2 step to two lots of 4.  Eight such blocks
 * are done side by side, turned so that the loops over v become vectors.
 */
static inline void square8x8(double *restrict re, double *restrict im)
{
  static const double wr[4] = { 1, H, 0, -H }, wi[4] = { 0, -H, -1, -H };
  double r[8][8], i[8][8];
  int j, v, h;

  for (j = 0; j < 8; j++)
    for (v = 0; v < 8; v++) {
      r[j][v] = re[8 * v + j];
      i[j][v] = im[8 * v + j];
    }
  for (j = 0; j < 4; j++)
#pragma omp simd
    for (v = 0; v < 8; v++) {
      double xr = r[j][v] - r[j + 4][v], xi = i[j][v] - i[j + 4][v];
      r[j][v] += r[j + 4][v];
      i[j][v] += i[j + 4][v];
      r[j + 4][v] = xr * wr[j] - xi * wi[j];
      i[j + 4][v] = xr * wi[j] + xi * wr[j];
    }
  for (h = 0; h < 8; h += 4)
#pragma omp simd
    for (v = 0; v < 8; v++) {
      double a[4], b[4];
      a[0] = r[h][v]; a[1] = r[h + 1][v];
      a[2] = r[h + 2][v]; a[3] = r[h + 3][v];
      b[0] = i[h][v]; b[1] = i[h + 1][v];
      b[2] = i[h + 2][v]; b[3] = i[h + 3][v];
      square4(a, b);
      r[h][v] = a[0]; r[h + 1][v] = a[1];
      r[h + 2][v] = a[2]; r[h + 3][v] = a[3];
      i[h][v] = b[0]; i[h + 1][v] = b[1];
      i[h + 2][v] = b[2]; i[h + 3][v] = b[3];
    }
  for (j = 0; j < 4; j++)
#pragma omp simd
    for (v = 0; v < 8; v++) {
      double xr = r[j + 4][v] * wr[j] + i[j + 4][v] * wi[j];
      double xi = i[j + 4][v] * wr[j] - r[j + 4][v] * wi[j];
      r[j + 4][v] = r[j][v] - xr;
      i[j + 4][v] = i[j][v] - xi;
      r[j][v] += xr;
      i[j][v] += xi;
    }
  for (j = 0; j < 8; j++)
    for (v = 0; v < 8; v++) {
      re[8 * v + j] = r[j][v];
      im[8 * v + j] = i[j][v];
    }
}

/* ---- squaring modulo M ------------------------------------------------ */

struct work {
  long q, len;                /* M = K B^q + c, transform length */
  int64_t K, c, a;
  double *x;                  /* the number, q + 1 digits */
  double *re, *im;            /* the transform */
  double *sq;                 /* the square, 2 len digits, not carried */
  double *wr, *wi;            /* exp(i pi j / 2 len) */
  struct twiddle tw[32];      /* tw[m] is for steps with s = 2^m */
  double err;                 /* largest distance from a whole number */
};

static int lg(long v) { int m = 0; while (v > 1) { v >>= 1; m++; } return m; }

static void work_init(struct work *w, const struct number *u, int64_t a)
{
  long j;
  int m;
  memset(w, 0, sizeof *w);
  w->q = u->n / 4;
  w->K = u->k;
  for (j = 0; j < u->n % 4; j++) w->K *= 21;
  w->c = u->c;
  w->a = a;
  /* everything below 2^53 stays exact */
  if ((double)w->K * w->K * llabs(w->c) * a > 4e15 || w->K > 1 << 22)
    die("the ends of this number are too long for this method");
  /* 512 is skipped, its sixteenths are too short for square8x8 */
  for (w->len = 256; w->len < w->q + 1 || w->len == 512; w->len *= 2);
  w->x = (double *)get(w->len + 2 * PAD, sizeof(double)) + PAD;
  w->re = get(w->len, sizeof(double));
  w->im = get(w->len, sizeof(double));
  w->sq = (double *)get(2 * w->len + 2 * PAD, sizeof(double)) + PAD;
  w->wr = get(w->len, sizeof(double));
  w->wi = get(w->len, sizeof(double));
  for (j = 0; j < w->len; j++) {
    w->wr[j] = cos(PI * j / (2.0 * w->len));
    w->wi[j] = sin(PI * j / (2.0 * w->len));
  }
  for (m = lg(w->len) - 2; m >= 2; m -= 2) w->tw[m] = twiddles(1L << m);
}

static void work_free(struct work *w)
{
  int m;
  free(w->x - PAD);
  free(w->re);
  free(w->im);
  free(w->sq - PAD);
  free(w->wr);
  free(w->wi);
  for (m = 0; m < 32; m++) if (w->tw[m].r1) twiddles_free(&w->tw[m]);
}

/* 1/16 of the transform, by itself: the rest of the way down, square, up. */
static void square_part(struct work *w, double *re, double *im, long size)
{
  long s, b;
  for (s = size / 4; s >= 4; s /= 4)
    for (b = 0; b < size; b += 4 * s)
      forward4(re + b, im + b, s, &w->tw[lg(s)], 0, s);
  /* s is now 1 or 2, so blocks of 4 or 8 points are left */
  if (s == 1)
    for (b = 0; b < size; b += 4) square4(re + b, im + b);
  else
    for (b = 0; b < size; b += 64) square8x8(re + b, im + b);
  for (s = s * 4; s < size; s *= 4)
    for (b = 0; b < size; b += 4 * s)
      inverse4(re + b, im + b, s, &w->tw[lg(s)], 0, s);
}

/*
 * Digits from..to-1 of the square after carrying, into y.  Three terms are
 * enough, as the uncarried digits are far below B^3, and no carry has to
 * wait for another.  The digits come out between -B and B.
 */
static inline void carried(const double *restrict sq, double *restrict y,
                           long count)
{
  const double inv = 1.0 / B, base = B;
  long i;
#pragma omp simd
  for (i = 0; i < count; i++) {
    double q0 = rint(sq[i] * inv), q1 = rint(sq[i - 1] * inv);
    double p1 = rint(q1 * inv), p2 = rint(rint(sq[i - 2] * inv) * inv);
    y[i] = (sq[i] - q0 * base) + (q1 - p1 * base) + p2;
  }
}

/* Digits from..to-1 of K low - c high, carried, into x. */
static void fold(struct work *w, long from, long to, double mul)
{
  double lo[STRIP + 8], hi[STRIP + 8], y[STRIP + 8], z[STRIP + 8];
  const double inv = 1.0 / B, base = B, K = w->K * mul, c = w->c * mul;
  double *restrict x = w->x;
  long i, start = from - 2, count = to - start;

  /* below digit 0 there is nothing, from digit q up only the high part */
  carried(w->sq + (start < 0 ? 0 : start), lo + (start < 0 ? -start : 0),
      count - (start < 0 ? -start : 0));
  carried(w->sq + w->q + start, hi, count);
  for (i = start; i < 0; i++) lo[i - start] = hi[i - start] = 0;
  for (i = w->q > start ? w->q : start; i < to; i++) lo[i - start] = 0;
#pragma omp simd
  for (i = 0; i < count; i++) y[i] = K * lo[i] - c * hi[i];
  z[0] = 0;
#pragma omp simd
  for (i = 1; i < count; i++)
    z[i] = y[i] - rint(y[i] * inv) * base + rint(y[i - 1] * inv);
#pragma omp simd
  for (i = 2; i < count; i++)
    x[start + i] = z[i] - rint(z[i] * inv) * base + rint(z[i - 1] * inv);
}

/* Brings the few digits from q up back below K, using K B^q = -c. */
static void trim(struct work *w)
{
  double *x = w->x;
  long i, q = w->q;
  int64_t h = 0, t, carry;
  for (i = q + 5; i >= q; i--) {
    h = h * B + (int64_t)x[i];
    x[i] = 0;
  }
  t = llrint((double)h / w->K);
  x[q] = (double)(h - t * w->K);
  carry = -w->c * t;
  for (i = 0; carry && i < q; i++) {
    int64_t v = (int64_t)x[i] + carry;
    carry = llrint((double)v / B);
    x[i] = (double)(v - carry * B);
  }
  x[q] += (double)carry;
}

/*
 * steps squarings, each followed by a multiplication by a if that bit of the
 * exponent is set.  first is the bit the first squaring goes with.
 */
static void run(struct work *w, const uint64_t *e, long first, long steps)
{
  const long len = w->len, part = len / 16, q = w->q;
  const struct twiddle *t1 = &w->tw[lg(len) - 2], *t2 = &w->tw[lg(len) - 4];
  const long wide = part < STRIP ? part : STRIP;
  double err = w->err;

  /* short numbers would spend longer waiting for the threads than working */
#pragma omp parallel reduction(max : err) if (len >= 8192)
  {
    long step, j, m, b, i;
    for (step = 0; step < steps; step++) {
      long bit = first - step;
      double mul = e[bit / 64] >> (bit % 64) & 1 ? w->a : 1;
      /* turn the digits, first two steps down, a strip of columns
               at a time */
#pragma omp for schedule(static)
      for (j = 0; j < part; j += wide) {
        for (b = 0; b < 16; b++) {
          long at = b * part + j;
          double *restrict re = w->re + at, *restrict im = w->im + at;
          const double *restrict x = w->x + at;
          const double *restrict wr = w->wr + at, *restrict wi = w->wi + at;
#pragma omp simd
          for (i = 0; i < wide; i++) {
            re[i] = x[i] * wr[i];
            im[i] = x[i] * wi[i];
          }
        }
        for (b = 0; b < 4; b++)
          forward4(w->re + b * part + j, w->im + b * part + j,
                             4 * part, t1, b * part + j, wide);
        for (b = 0; b < 16; b += 4)
          forward4(w->re + b * part + j, w->im + b * part + j,
                             part, t2, j, wide);
      }
#pragma omp for schedule(static)
      for (m = 0; m < 16; m++)
        square_part(w, w->re + m * part, w->im + m * part, part);
      /* the two steps back up, turn back and round */
#pragma omp for schedule(static)
      for (j = 0; j < part; j += wide) {
        const double scale = 1.0 / len;
        for (b = 0; b < 16; b += 4)
          inverse4(w->re + b * part + j, w->im + b * part + j,
                             part, t2, j, wide);
        for (b = 0; b < 4; b++)
          inverse4(w->re + b * part + j, w->im + b * part + j,
                             4 * part, t1, b * part + j, wide);
        for (b = 0; b < 16; b++) {
          long at = b * part + j;
          const double *restrict re = w->re + at, *restrict im = w->im + at;
          const double *restrict wr = w->wr + at, *restrict wi = w->wi + at;
          double *restrict lo = w->sq + at, *restrict hi = w->sq + len + at;
          double worst = 0;
#pragma omp simd reduction(max : worst)
          for (i = 0; i < wide; i++) {
            double l = (re[i] * wr[i] + im[i] * wi[i]) * scale;
            double h = (im[i] * wr[i] - re[i] * wi[i]) * scale;
            double el, eh;
            lo[i] = rint(l);
            hi[i] = rint(h);
            el = fabs(l - lo[i]);
            eh = fabs(h - hi[i]);
            worst = worst > el ? worst : el;
            worst = worst > eh ? worst : eh;
          }
          if (worst > err) err = worst;
        }
      }
#pragma omp for schedule(static)
      for (j = 0; j < q + 6; j += STRIP)
        fold(w, j, j + STRIP < q + 6 ? j + STRIP : q + 6, mul);
#pragma omp single
      trim(w);
    }
  }
  w->err = err;
}

/* ---- the test --------------------------------------------------------- */

/* Starts x at a / K modulo M.  Returns 0 if K and c have a common factor. */
static int work_start(struct work *w)
{
  int64_t j;
  /* (a + j M) / K = j B^q + (a + j c) / K for the j that makes it whole */
  if (gcd(w->K, w->c) != 1) return 0;
  for (j = 0; (w->a + j * (w->c % w->K)) % w->K; j++);
  if (j > w->K / 2) j -= w->K;
  memset(w->x - PAD, 0, (w->len + 2 * PAD) * sizeof(double));
  w->x[0] = (double)((w->a + j * w->c) / w->K);
  w->x[w->q] = (double)j;
  return 1;
}

/* Makes digits 0 to q-1 lie in 0..B-1; digit q takes what is left. */
static void carry_up(int64_t *y, long q)
{
  long i;
  for (i = 0; i < q; i++) {
    int64_t t = y[i] >= 0 ? y[i] / B : -((B - 1 - y[i]) / B);
    y[i] -= t * B;
    y[i + 1] += t;
  }
}

/*
 * The value itself, K x modulo N, as len + 4 base 21 digits lowest first.
 */
static unsigned char *value(const struct work *w, const struct number *u)
{
  long i, j, q = w->q, size = u->len + 8;
  unsigned char *out = get(size, 1);
  int64_t *y = get(q + 2, sizeof *y), t;
  int pass;

  for (i = 0; i <= q; i++) y[i] = (int64_t)w->x[i] * w->K;
  carry_up(y, q);
  for (pass = 0; pass < 3; pass++) {
    t = y[q] / w->K;
    y[q] -= t * w->K;
    y[0] -= w->c * t;
    carry_up(y, q);
  }
  if (y[q] < 0) {
    y[q] += w->K;
    y[0] += w->c;
    carry_up(y, q);
  }
  /* now it is not negative, and at most a little more than M */
  for (i = 0; i <= q; i++) {
    int64_t v = y[i];
    for (j = 4 * i; v && j < size; j++) { out[j] = v % 21; v /= 21; }
  }
  free(y);
  /* take away N while it fits */
  for (;;) {
    int borrow = 0;
    for (i = size - 1; i >= 0; i--) {
      int nd = i < u->len ? u->dig[i] : 0;
      if (out[i] != nd) { if (out[i] < nd) return out; break; }
    }
    for (i = 0; i < size; i++) {
      int v = out[i] - (i < u->len ? u->dig[i] : 0) - borrow;
      borrow = v < 0;
      out[i] = v + 21 * borrow;
    }
  }
}

/* 1 if the value is 1, -1 if it is N - 1, else 0; its last digits in tail */
static int plus_minus_one(const struct work *w, const struct number *u,
                          char tail[13])
{
  unsigned char *v = value(w, u);
  long i, size = u->len + 8;
  int one = v[0] == 1, minus = v[0] + 1 == u->dig[0];
  for (i = 1; i < size; i++) {
    if (v[i]) one = 0;
    if (v[i] != (i < u->len ? u->dig[i] : 0)) minus = 0;
  }
  for (i = 0; i < 12; i++) tail[11 - i] = DIGITS[v[i]];
  tail[12] = 0;
  free(v);
  return one ? 1 : minus ? -1 : 0;
}

struct save {
  char magic[8], name[64];
  int64_t a, bit, q, passed;    /* bit: squarings still to do */
  double err, spent;
  uint64_t sum;
};

static uint64_t checksum(const struct save *s, const double *x, long count)
{
  const unsigned char *p = (const unsigned char *)s;
  uint64_t h = 14695981039346656037u, v;
  size_t i;
  long j;
  for (i = 0; i < offsetof(struct save, sum); i++)
    h = (h ^ p[i]) * 1099511628211u;
  for (j = 0; j < count; j++) {
    memcpy(&v, x + j, 8);
    h = (h ^ v) * 1099511628211u;
    h ^= h >> 29;
  }
  return h;
}

static void save_name(char *out, size_t size, const struct number *u, int64_t a)
{
  char clean[64];
  int i, j = 0;
  for (i = 0; u->name[i]; i++)
    clean[j++] = isalnum((unsigned char)u->name[i]) ? u->name[i] : '_';
  clean[j] = 0;
  snprintf(out, size, "last3-%s-%d.save", clean, (int)a);
}

static void save_write(const char *file, struct save *s, const struct work *w)
{
  char tmp[160];
  FILE *f;
  int ok;
  s->q = w->q;
  s->err = w->err;
  s->sum = checksum(s, w->x, w->q + 1);
  snprintf(tmp, sizeof tmp, "%s.new", file);
  if (!(f = fopen(tmp, "wb"))) { perror(tmp); return; }
  ok = fwrite(s, sizeof *s, 1, f) == 1 &&
         fwrite(w->x, sizeof(double), w->q + 1, f) == (size_t)(w->q + 1);
  ok = !fclose(f) && ok;
  if (!ok || rename(tmp, file)) perror(file);
}

static int save_read(const char *file, struct save *s, struct work *w,
                     const struct save *want)
{
  struct save r;
  FILE *f = fopen(file, "rb");
  int ok;
  if (!f) return 0;
  ok = fread(&r, sizeof r, 1, f) == 1 && !memcmp(r.magic, want->magic, 8) &&
         !memcmp(r.name, want->name, 64) && r.a == want->a && r.q == w->q &&
         r.bit >= 0 && r.bit < want->bit + 1 &&
         fread(w->x, sizeof(double), w->q + 1, f) == (size_t)(w->q + 1) &&
         r.sum == checksum(&r, w->x, w->q + 1);
  fclose(f);
  if (!ok) {
    fprintf(stderr, "last3: %s is not usable, starting over\n", file);
    return 0;
  }
  *s = r;
  w->err = r.err;
  return 1;
}

/* Returns 1 for a probable prime, 0 for composite, -1 if stopped. */
static int test(const char *text, int64_t a, int quiet)
{
  struct number u;
  struct work w;
  struct save s;
  char file[128], tail[13] = "";
  double t0 = now(), saved = t0, shown = t0, spent;
  long total, batch = 64;
  int result, tty = isatty(1) && !quiet;

  number_read(&u, text);
  if (!quiet) {
    printf("%s, %ld digits, = (%lld * 21^%ld %c %lld) / %lld\n", u.name, u.len,
               (long long)u.k, u.n, u.c < 0 ? '-' : '+', llabs(u.c), (long long)u.d);
    fflush(stdout);
  }
  if (!number_exponent(&u)) {
    if (!quiet) printf("  composite: it is even\n");
    number_free(&u);
    return 0;
  }
  work_init(&w, &u, a);
  if (!work_start(&w)) {
    /* a prime dividing both also divides N, as it cannot divide d */
    if (!quiet) printf("  composite: divisible by a factor of %lld\n",
                           (long long)gcd(w.K, w.c));
    work_free(&w);
    number_free(&u);
    return 0;
  }

  memset(&s, 0, sizeof s);
  memcpy(s.magic, "last3 1", 8);
  strcpy(s.name, u.name);
  s.a = a;
  s.bit = u.bits - 1;         /* the top bit is done, the value is a */
  total = u.bits - 1;
  save_name(file, sizeof file, &u, a);
  if (!quiet && save_read(file, &s, &w, &s))
    printf("  going on from %s, %.1f%% done\n", file, 100.0 * (total - s.bit) / total);
  fflush(stdout);

  /*
     * N - 1 = 2^twos * odd.  N passes if a^odd is 1 or -1, or if one of the
     * squarings after that, but not the last, gives -1.
     */
  while (s.bit > 0) {
    long steps = s.bit > u.twos ? s.bit - u.twos : 1;
    double t = now();
    if (steps > batch) steps = batch;
    run(&w, u.e, s.bit - 1, steps);
    s.bit -= steps;
    spent = now() - t;
    s.spent += spent;
    if (steps == batch && spent < 0.3) batch *= 2;
    if (w.err > 0.4) die("rounding errors are too large, the result would be wrong");
    if (s.bit <= u.twos && s.bit > 0) {
      int pm = plus_minus_one(&w, &u, tail);
      if (pm == -1 || (pm == 1 && s.bit == u.twos)) s.passed = 1;
    }
    t = now();
    if (tty && t - shown > 1) {
      shown = t;
      printf("\r  %5.1f%%, about %.0f minutes to go   ", 100.0 * (total - s.bit) / total,
                   s.spent / (total - s.bit) * s.bit / 60);
      fflush(stdout);
    }
    if (!quiet && s.bit > 0 && (stop || t - saved > 60)) {
      saved = t;
      save_write(file, &s, &w);
    }
    if (stop) {
      if (!quiet) printf("%s  stopped at %.1f%%, place kept in %s\n", tty ? "\r" : "",
                               100.0 * (total - s.bit) / total, file);
      work_free(&w);
      number_free(&u);
      return -1;
    }
  }

  /* the full power must be 1 if N is prime, so this is a second look */
  result = plus_minus_one(&w, &u, tail) == 1;
  if (s.passed && !result) die("the two checks disagree, something went wrong");
  result = s.passed;
  if (!quiet) {
    printf("%s  %s to base %d\n", tty ? "\r" : "",
               result ? "probable prime: passes the strong test" :
            "composite: fails the strong test", (int)a);
    printf("  %d^(N-1) mod N ends in %s, %ld squarings in %.1f s, "
               "rounding error at most %.4f\n",
               (int)a, tail, total, s.spent, w.err);
    fflush(stdout);
    remove(file);
  }
  work_free(&w);
  number_free(&u);
  return result;
}

/* ---- -c --------------------------------------------------------------- */

/* The primes are entries of the same list that have been proven prime. */
static const struct { const char *text; int prime; } known[] = {
  { "K^219 6FK", 1 }, { "E 9^227 K", 1 }, { "F 0^357 F9K", 1 },
  { "F C^310 8", 1 }, { "GF C^155 8", 1 },
  { "K^220 6FK", 0 }, { "E 9^229 K", 0 }, { "F 0^358 F9K", 0 },
  { "F C^312 8", 0 }, { "G 0^400 FK", 0 },
  { "A^1630 6FK", 0 }, { "A^1632 6FK", 0 }, { "4 0^2000 9G", 0 },
  { "C F^2001 0K", 0 },
};

static int check(int64_t a)
{
  int bad = 0;
  size_t i;
  for (i = 0; i < sizeof known / sizeof *known; i++) {
    int r = test(known[i].text, a, 1);
    printf("%-14s %-14s %s\n", known[i].text, r ? "probable prime" : "composite",
               r == known[i].prime ? "ok" : "WRONG");
    bad += r != known[i].prime;
  }
  return bad != 0;
}

int main(int argc, char **argv)
{
  struct sigaction sa;
  long a = 5;
  int opt, i, r, checking = 0, composite = 0;

  while ((opt = getopt(argc, argv, "a:t:c")) != -1) {
    if (opt == 'a') a = strtol(optarg, NULL, 10);
    else if (opt == 'c') checking = 1;
    else if (opt == 't') {
#ifdef _OPENMP
      int t = atoi(optarg);
      if (t < 1) die("bad number of threads");
      omp_set_num_threads(t);
#endif
    } else {
      fprintf(stderr, "usage: last3 [-a base] [-t threads] [1 | 2 | 3 | 'digits']...\n"
              "       last3 -c\n");
      return 2;
    }
  }
  if (a < 2 || a > 100) die("the base must be 2 to 100");
  if (checking) return check(a);

  memset(&sa, 0, sizeof sa);
  sa.sa_handler = on_signal;
  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);

  for (i = optind; i < argc || i == optind; i++) {
    const char *arg = i < argc ? argv[i] : NULL;
    int j, which = -1;
    if (arg && arg[0] >= '1' && arg[0] <= '3' && !arg[1]) which = arg[0] - '1';
    for (j = 0; j < 3; j++) {
      if (which >= 0 && j != which) continue;
      r = test(arg && which < 0 ? arg : last3[j], a, 0);
      if (r < 0) return 3;
      if (r == 0) composite = 1;
      if (arg) break;
    }
  }
  return composite;
}
