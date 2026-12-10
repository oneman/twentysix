/* primegen26.c - an explicit point for every prime on the 26 variable
 * prime representing polynomial (Jones, Sato, Wada, Wiens 1976).
 *
 * The polynomial (pg26_brackets) is the one printed as (1) in the paper.
 * Its 14 brackets are the 14 equations of their Theorem 2.12 with k
 * replaced by k + 1, so here the theorem's k is K = k + 1 and the prime
 * is K + 1 = k + 2. The proof of the theorem says how to choose the 26
 * numbers when K + 1 is prime; primegen26() follows it step by step:
 *
 *   g        K! + 1 = (g + 1)(K + 1)             Wilson's theorem
 *   f, n     (n+1)(2K) = psi_{2K+1}(2K), f = chi_{2K+1}(2K)   Lemma 2.3
 *   p, q, z  p = (n+1)^K, q = (p+1)^n, z = p^(K+1)            Lemma 2.11
 *   h, j, w  h + j = q mod z, h = z - K!(h+j), w = (q - (h+j)) / z
 *   e        p + q + z + 2n
 *   a, o     (a+1) e = psi_{e+1}(e), o = chi_{e+1}(e)         Lemma 2.3
 *   y, x     y = psi_a(n), x = chi_a(n)
 *   l, m, i  l = psi_a(K), m = chi_a(K), i = (l - K) / (a - 1)
 *   v        y - n - l
 *   b, s, t  the quotients of Lemma 2.4 in equations (12)-(14)
 *   u, r     u = chi_a(J), 4 r y^2 = psi_a(J), J = 2n psi_a(2n)
 *   c, d     with B = a + u^2 (u^2 - a): x + c u = chi_B(n),
 *            n + 4 d y = psi_B(n)                     Corollary 2.6
 *
 * where chi_A(j) + psi_A(j) sqrt(A^2-1) = (A + sqrt(A^2-1))^j are the
 * solutions of the Pell equation x^2 - (A^2-1) y^2 = 1. For J, Davis's
 * Lemma 2.11 gives psi(m)^2 | psi(m psi(m)); with m = 2n, psi_a(2n) =
 * 2xy, so 4y^2 divides psi_a(J) and r is a whole number. (Zheng, for
 * the prime 2, used J = 4a psi_a(4a) instead.)
 *
 * The numbers are astronomically large. Already for the prime 2, a has
 * 56 digits and u has about 2^551 * 183 bits; for the prime 3, a has
 * about 2^3887 bits. So only the numbers that fit in `limit` bits are
 * computed exactly. Every one of the 26 is also computed modulo a few
 * random 62 bit primes M, which needs only modular arithmetic:
 *
 *   q mod M      powering p + 1 to the exact exponent n
 *   a mod M      a power of (e+1) + sqrt((e+1)^2-1) to the exponent e,
 *                which is reduced modulo the order of SL2(Z/N), and the
 *                division by e done by first dividing out the part of e
 *                that shares primes with N (see a_mod_t)
 *   u mod M      the index J is needed modulo |SL2(Z/M)| = M(M^2-1), so
 *                a is needed modulo T = M(M^2-1) too
 *
 * Every bracket whose variables are all exact is computed exactly. The
 * others are checked to be 0 modulo every M: that is a check of the
 * arithmetic, while that they are exactly 0 (and the quotients are whole
 * numbers) is what the theorem proves.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "primegen26.h"

#define V(ch) ((ch) - 'a')

const uint32_t pg26_uses[PG26_EQS] = {
#define U(ch) (1u << V(ch))
  U('w') | U('z') | U('h') | U('j') | U('q'),
  U('g') | U('k') | U('h') | U('j') | U('z'),
  U('n') | U('p') | U('q') | U('z') | U('e'),
  U('k') | U('n') | U('f'),
  U('e') | U('a') | U('o'),
  U('a') | U('y') | U('x'),
  U('r') | U('y') | U('a') | U('u'),
  U('a') | U('u') | U('n') | U('d') | U('y') | U('x') | U('c'),
  U('n') | U('l') | U('v') | U('y'),
  U('a') | U('l') | U('m'),
  U('a') | U('i') | U('k') | U('l'),
  U('p') | U('l') | U('a') | U('n') | U('b') | U('m'),
  U('q') | U('y') | U('a') | U('p') | U('s') | U('x'),
  U('z') | U('p') | U('l') | U('a') | U('t') | U('m'),
#undef U
};

/* ------------------------------------------------------------------ */
/* the polynomial                                                       */

static void bracket(int i, mpz_t out, mpz_t *const v, const mpz_t mod)
{
#define X(ch) v[V(ch)]
  mpz_t t, s, r;
  mpz_inits(t, s, r, NULL);

  switch (i) {
  case 0:     /* wz + h + j - q */
    mpz_mul(out, X('w'), X('z'));
    mpz_add(out, out, X('h'));
    mpz_add(out, out, X('j'));
    mpz_sub(out, out, X('q'));
    break;
  case 1:     /* (gk + 2g + k + 1)(h + j) + h - z */
    mpz_mul(t, X('g'), X('k'));
    mpz_addmul_ui(t, X('g'), 2);
    mpz_add(t, t, X('k'));
    mpz_add_ui(t, t, 1);
    mpz_add(s, X('h'), X('j'));
    mpz_mul(out, t, s);
    mpz_add(out, out, X('h'));
    mpz_sub(out, out, X('z'));
    break;
  case 2:     /* 2n + p + q + z - e */
    mpz_mul_2exp(out, X('n'), 1);
    mpz_add(out, out, X('p'));
    mpz_add(out, out, X('q'));
    mpz_add(out, out, X('z'));
    mpz_sub(out, out, X('e'));
    break;
  case 3:     /* 16(k+1)^3 (k+2) (n+1)^2 + 1 - f^2 */
    mpz_add_ui(t, X('k'), 1);
    mpz_pow_ui(out, t, 3);
    mpz_add_ui(t, X('k'), 2);
    mpz_mul(out, out, t);
    mpz_mul_2exp(out, out, 4);
    mpz_add_ui(t, X('n'), 1);
    mpz_mul(out, out, t);
    mpz_mul(out, out, t);
    mpz_add_ui(out, out, 1);
    mpz_submul(out, X('f'), X('f'));
    break;
  case 4:     /* e^3 (e+2) (a+1)^2 + 1 - o^2 */
    mpz_pow_ui(out, X('e'), 3);
    mpz_add_ui(t, X('e'), 2);
    mpz_mul(out, out, t);
    mpz_add_ui(t, X('a'), 1);
    mpz_mul(out, out, t);
    mpz_mul(out, out, t);
    mpz_add_ui(out, out, 1);
    mpz_submul(out, X('o'), X('o'));
    break;
  case 5:     /* (a^2 - 1) y^2 + 1 - x^2 */
    mpz_mul(t, X('a'), X('a'));
    mpz_sub_ui(t, t, 1);
    mpz_mul(out, X('y'), X('y'));
    mpz_mul(out, out, t);
    mpz_add_ui(out, out, 1);
    mpz_submul(out, X('x'), X('x'));
    break;
  case 6:     /* 16 r^2 y^4 (a^2 - 1) + 1 - u^2 */
    mpz_mul(t, X('a'), X('a'));
    mpz_sub_ui(t, t, 1);
    mpz_mul(s, X('r'), X('y'));
    mpz_mul(s, s, X('y'));
    mpz_mul(out, s, s);
    mpz_mul(out, out, t);
    mpz_mul_2exp(out, out, 4);
    mpz_add_ui(out, out, 1);
    mpz_submul(out, X('u'), X('u'));
    break;
  case 7:     /* ((a + u^2(u^2 - a))^2 - 1)(n + 4dy)^2 + 1 - (x + cu)^2 */
    mpz_mul(t, X('u'), X('u'));
    if (mod)
      mpz_mod(t, t, mod);
    mpz_sub(s, t, X('a'));
    mpz_mul(t, t, s);
    mpz_add(t, t, X('a'));          /* B = a + u^2(u^2 - a) */
    if (mod)
      mpz_mod(t, t, mod);
    mpz_mul(t, t, t);
    mpz_sub_ui(t, t, 1);
    mpz_mul(s, X('d'), X('y'));
    mpz_mul_2exp(s, s, 2);
    mpz_add(s, s, X('n'));
    mpz_mul(out, s, s);
    mpz_mul(out, out, t);
    mpz_add_ui(out, out, 1);
    mpz_mul(r, X('c'), X('u'));
    mpz_add(r, r, X('x'));
    mpz_submul(out, r, r);
    break;
  case 8:     /* n + l + v - y */
    mpz_add(out, X('n'), X('l'));
    mpz_add(out, out, X('v'));
    mpz_sub(out, out, X('y'));
    break;
  case 9:     /* (a^2 - 1) l^2 + 1 - m^2 */
    mpz_mul(t, X('a'), X('a'));
    mpz_sub_ui(t, t, 1);
    mpz_mul(out, X('l'), X('l'));
    mpz_mul(out, out, t);
    mpz_add_ui(out, out, 1);
    mpz_submul(out, X('m'), X('m'));
    break;
  case 10:    /* ai + k + 1 - l - i */
    mpz_mul(out, X('a'), X('i'));
    mpz_add(out, out, X('k'));
    mpz_add_ui(out, out, 1);
    mpz_sub(out, out, X('l'));
    mpz_sub(out, out, X('i'));
    break;
  case 11:    /* p + l(a - n - 1) + b(2an + 2a - n^2 - 2n - 2) - m */
    mpz_sub(t, X('a'), X('n'));
    mpz_sub_ui(t, t, 1);
    mpz_mul(out, X('l'), t);
    mpz_add(out, out, X('p'));
    mpz_add_ui(s, X('n'), 1);       /* 2a(n+1) - (n+1)^2 - 1 */
    mpz_mul(t, X('a'), s);
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, s, s);
    mpz_sub_ui(t, t, 1);
    mpz_addmul(out, X('b'), t);
    mpz_sub(out, out, X('m'));
    break;
  case 12:    /* q + y(a - p - 1) + s(2ap + 2a - p^2 - 2p - 2) - x */
    mpz_sub(t, X('a'), X('p'));
    mpz_sub_ui(t, t, 1);
    mpz_mul(out, X('y'), t);
    mpz_add(out, out, X('q'));
    mpz_add_ui(s, X('p'), 1);       /* 2a(p+1) - (p+1)^2 - 1 */
    mpz_mul(t, X('a'), s);
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, s, s);
    mpz_sub_ui(t, t, 1);
    mpz_addmul(out, X('s'), t);
    mpz_sub(out, out, X('x'));
    break;
  case 13:    /* z + pl(a - p) + t(2ap - p^2 - 1) - pm */
    mpz_sub(t, X('a'), X('p'));
    mpz_mul(out, X('p'), X('l'));
    mpz_mul(out, out, t);
    mpz_add(out, out, X('z'));
    mpz_mul(t, X('a'), X('p'));
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, X('p'), X('p'));
    mpz_sub_ui(t, t, 1);
    mpz_addmul(out, X('t'), t);
    mpz_submul(out, X('p'), X('m'));
    break;
  }
  if (mod)
    mpz_mod(out, out, mod);
  mpz_clears(t, s, r, NULL);
#undef X
}

void pg26_brackets(mpz_t br[PG26_EQS], mpz_t *const v, const mpz_t mod)
{
  int i;
  for (i = 0; i < PG26_EQS; i++)
    bracket(i, br[i], v, mod);
}

void pg26_eval(mpz_t value, mpz_t *const v, const mpz_t mod)
{
  mpz_t br[PG26_EQS], sum;
  int i;

  mpz_init_set_ui(sum, 1);
  for (i = 0; i < PG26_EQS; i++) {
    mpz_init(br[i]);
    bracket(i, br[i], v, mod);
    mpz_submul(sum, br[i], br[i]);
    mpz_clear(br[i]);
  }
  mpz_add_ui(value, v[V('k')], 2);
  mpz_mul(value, value, sum);
  if (mod)
    mpz_mod(value, value, mod);
  mpz_clear(sum);
}

/* ------------------------------------------------------------------ */
/* sizes of numbers too big to hold                                     */

static pg26_size sz_norm(pg26_size s)
{
  while (s.h > 0 && s.x < 1000) {
    s.x = exp2(s.x);
    s.h--;
  }
  while (s.x >= 0x1p1000) {
    s.x = log2(s.x);
    s.h++;
  }
  return s;
}

static pg26_size sz_num(double x)
{
  pg26_size s = { 0, x };
  return sz_norm(s);
}

static pg26_size sz_mpz(const mpz_t z)
{
  pg26_size s;
  long ex;
  double m;

  if (mpz_sizeinbase(z, 2) < 1000)
    return sz_num(fabs(mpz_get_d(z)));
  m = mpz_get_d_2exp(&ex, z);
  s.h = 1;
  s.x = (double)ex + log2(fabs(m));
  return sz_norm(s);
}

static pg26_size sz_log2(pg26_size s)
{
  if (s.h > 0)
    s.h--;
  else
    s.x = s.x > 1 ? log2(s.x) : 0;
  return sz_norm(s);
}

static pg26_size sz_exp2(pg26_size s)
{
  s.h++;
  return sz_norm(s);
}

static pg26_size sz_add(pg26_size a, pg26_size b)
{
  if (a.h != b.h)
    return a.h > b.h ? a : b;
  if (a.h == 0)
    return sz_num(a.x + b.x);
  if (a.h == 1) {
    double m = fmax(a.x, b.x), d = fabs(a.x - b.x);
    a.x = m + log2(1 + exp2(-d));
    return sz_norm(a);
  }
  return a.x > b.x ? a : b;
}

static pg26_size sz_mul(pg26_size a, pg26_size b)
{
  if (a.h == 0 && b.h == 0 && (a.x < 2 || b.x < 2 || a.x * b.x < 1e300))
    return sz_num(a.x * b.x);
  return sz_exp2(sz_add(sz_log2(a), sz_log2(b)));
}

static pg26_size sz_div(pg26_size a, pg26_size b)
{
  if (a.h == 0 && b.h == 0)
    return sz_num(b.x > 0 ? a.x / b.x : a.x);
  if (a.h == b.h && a.h == 1)
    return sz_norm((pg26_size){ 1, a.x - b.x > 0 ? a.x - b.x : 0 });
  if (a.h == 1 && b.h == 0)
    return sz_norm((pg26_size){ 1, a.x - (b.x > 1 ? log2(b.x) : 0) });
  return a;
}

static pg26_size sz_pow(pg26_size b, pg26_size e)
{
  return sz_exp2(sz_mul(e, sz_log2(b)));
}

/* psi_A(j), about (2A)^(j-1), and chi_A(j), about (2A)^j / 2 */
static pg26_size sz_psi(pg26_size A, pg26_size j)
{
  pg26_size A2 = sz_mul(A, sz_num(2));
  return sz_div(sz_pow(A2, j), A2);
}

static pg26_size sz_chi(pg26_size A, pg26_size j)
{
  return sz_div(sz_pow(sz_mul(A, sz_num(2)), j), sz_num(2));
}

void pg26_size_str(char *buf, size_t len, pg26_size s)
{
  char pre[64] = "";
  int i;

  for (i = 0; i < s.h && i < 8; i++)
    strcat(pre, "2^");
  if (s.h == 0 && s.x < 1e15)
    snprintf(buf, len, "%.0f", s.x);
  else if (s.h == 0)
    snprintf(buf, len, "%.4g", s.x);
  else
    snprintf(buf, len, "%s%.6g", pre, s.x);
}

void pg26_mpz_str(char *buf, size_t len, const mpz_t z, int width)
{
  char *s;
  size_t n;
  void (*freefunc)(void *, size_t);

  /* turning a number of millions of digits to decimal takes a while:
   * then show only its leading digits and its length */
  if (mpz_sizeinbase(z, 2) > 30000) {
    long ex;
    double m = mpz_get_d_2exp(&ex, z);
    double l10 = log10(fabs(m)) + ex * log10(2.0);
    snprintf(buf, len, "%s%.*f...(%.0f digits)", mpz_sgn(z) < 0 ? "-" : "",
             width / 2 > 15 ? 15 : width / 2 < 1 ? 1 : width / 2,
             pow(10, l10 - floor(l10)), floor(l10) + 1);
    return;
  }
  s = mpz_get_str(NULL, 10, z);
  n = strlen(s);
  if ((int)n <= width)
    snprintf(buf, len, "%s", s);
  else
    snprintf(buf, len, "%.*s...%s (%zu digits)", width / 2, s,
             s + n - width / 2 + 3, n - (s[0] == '-'));
  mp_get_memory_functions(NULL, NULL, &freefunc);
  freefunc(s, n + 1);
}

double pg26_size_height(pg26_size s)
{
  double x = s.x, n = s.h;

  while (x > 1) {
    x = log2(x);
    n++;
  }
  return n + (x > 0 ? x : 0);
}

/* ------------------------------------------------------------------ */
/* Pell equation solutions                                              */

/* chi + psi sqrt(A^2-1) = (A + sqrt(A^2-1))^j, modulo mod if not NULL */
static void pell(mpz_t chi, mpz_t psi, const mpz_t A, const mpz_t j,
                 const mpz_t mod)
{
  mpz_t D, x, y, t1, t2;
  long bit;

  mpz_inits(D, x, y, t1, t2, NULL);
  mpz_mul(D, A, A);
  mpz_sub_ui(D, D, 1);
  if (mod)
    mpz_mod(D, D, mod);
  mpz_set_ui(x, 1);
  mpz_set_ui(y, 0);
  for (bit = (long)mpz_sizeinbase(j, 2) - 1; bit >= 0; bit--) {
    /* square: (x + y s)^2 = x^2 + D y^2 + 2xy s */
    mpz_mul(t1, x, x);
    mpz_mul(t2, y, y);
    mpz_mul(t2, t2, D);
    mpz_mul(y, x, y);
    mpz_mul_2exp(y, y, 1);
    mpz_add(x, t1, t2);
    if (mod) {
      mpz_mod(x, x, mod);
      mpz_mod(y, y, mod);
    }
    if (mpz_tstbit(j, bit)) {
      /* times (A + s): xA + Dy + (x + yA) s */
      mpz_mul(t1, x, A);
      mpz_addmul(t1, y, D);
      mpz_mul(t2, y, A);
      mpz_add(y, t2, x);
      mpz_set(x, t1);
      if (mod) {
        mpz_mod(x, x, mod);
        mpz_mod(y, y, mod);
      }
    }
  }
  if (chi)
    mpz_set(chi, x);
  if (psi)
    mpz_set(psi, y);
  mpz_clears(D, x, y, t1, t2, NULL);
}

static void pell_ui(mpz_t chi, mpz_t psi, unsigned long A, unsigned long j)
{
  mpz_t a, jj;
  mpz_init_set_ui(a, A);
  mpz_init_set_ui(jj, j);
  pell(chi, psi, a, jj, NULL);
  mpz_clears(a, jj, NULL);
}

/* ------------------------------------------------------------------ */
/* factoring numbers below 2^64 (for |SL2(Z/N)|)                        */

typedef struct {
  int n;
  uint64_t p[64];
  int e[64];
} factors;

static uint64_t mulmod(uint64_t a, uint64_t b, uint64_t m)
{
  return (uint64_t)((unsigned __int128)a * b % m);
}

static uint64_t gcd64(uint64_t a, uint64_t b)
{
  while (b) {
    uint64_t t = a % b;
    a = b;
    b = t;
  }
  return a;
}

static int isprime64(uint64_t n)
{
  mpz_t z;
  int r;
  mpz_init(z);
  mpz_import(z, 1, 1, sizeof n, 0, 0, &n);
  r = mpz_probab_prime_p(z, 40);
  mpz_clear(z);
  return r;
}

static uint64_t rho(uint64_t n)
{
  uint64_t c, x, y, d;

  if (n % 2 == 0)
    return 2;
  for (c = 1;; c++) {
    x = y = 2;
    d = 1;
    while (d == 1) {
      x = (mulmod(x, x, n) + c) % n;
      y = (mulmod(y, y, n) + c) % n;
      y = (mulmod(y, y, n) + c) % n;
      d = gcd64(x > y ? x - y : y - x, n);
    }
    if (d != n)
      return d;
  }
}

static void add_factor(factors *f, uint64_t p, int e)
{
  int i;
  for (i = 0; i < f->n; i++)
    if (f->p[i] == p) {
      f->e[i] += e;
      return;
    }
  f->p[f->n] = p;
  f->e[f->n++] = e;
}

static void factor64(factors *f, uint64_t n)
{
  uint64_t p, d;

  for (p = 2; p < 1000 && p * p <= n; p++)
    while (n % p == 0) {
      add_factor(f, p, 1);
      n /= p;
    }
  if (n == 1)
    return;
  if (isprime64(n)) {
    add_factor(f, n, 1);
    return;
  }
  d = rho(n);
  factor64(f, d);
  factor64(f, n / d);
}

/* ------------------------------------------------------------------ */
/* the witness                                                          */

/* what is known exactly about q's ingredients, for residues of e and q */
typedef struct {
  mpz_t *n, *p, *z, *q;   /* q may be NULL */
} qctx;

static void q_mod(mpz_t out, const qctx *c, const mpz_t m)
{
  mpz_t b;
  if (c->q) {
    mpz_mod(out, *c->q, m);
    return;
  }
  mpz_init(b);
  mpz_add_ui(b, *c->p, 1);
  mpz_powm(out, b, *c->n, m);
  mpz_clear(b);
}

static void e_mod(mpz_t out, const qctx *c, const mpz_t m)
{
  q_mod(out, c, m);
  mpz_add(out, out, *c->p);
  mpz_add(out, out, *c->z);
  mpz_addmul_ui(out, *c->n, 2);
  mpz_mod(out, out, m);
}

/* a mod T and o mod M, for T = M(M^2-1), without knowing e exactly.
 * (a+1) e = psi_A(e) with A = e + 1. Let e1 be the part of e made of
 * primes dividing T, and N = T e1. psi_A(e) mod N needs e only modulo
 * |SL2(Z/N)| (the power of A + sqrt(A^2-1) is the power of a matrix
 * [[A, A^2-1], [1, A]] of determinant 1). Since e1 divides both psi_A(e)
 * and N, (psi_A(e) mod N) / e1 is psi_A(e) / e1 mod T, and e / e1 is
 * prime to T. Returns 0 if something does not divide as it should. */
static int a_mod_t(mpz_t aT, mpz_t oM, uint64_t M, const qctx *qc)
{
  factors f = { 0 };
  mpz_t T, N, G, e1, pw, r, eG, eN, A, chi, psi, t, Mz;
  int i, c, ok = 1;

  mpz_inits(T, N, G, e1, pw, r, eG, eN, A, chi, psi, t, Mz, NULL);
  mpz_import(Mz, 1, 1, sizeof M, 0, 0, &M);
  add_factor(&f, M, 1);
  factor64(&f, M - 1);
  factor64(&f, M + 1);
  mpz_mul(T, Mz, Mz);
  mpz_sub_ui(T, T, 1);
  mpz_mul(T, T, Mz);

  mpz_set_ui(e1, 1);
  mpz_set_ui(G, 1);
  for (i = 0; i < f.n; i++) {
    int s = f.e[i];
    mpz_set_ui(pw, 1);
    for (c = 1; c < 100000; c++) {
      mpz_mul_ui(pw, pw, f.p[i]);
      e_mod(r, qc, pw);
      if (mpz_sgn(r))
        break;
      mpz_mul_ui(e1, e1, f.p[i]);
      s++;
    }
    /* |SL2(Z/l^s)| = l^(3s-2) (l^2 - 1) */
    mpz_ui_pow_ui(t, f.p[i], 3 * s - 2);
    mpz_mul(G, G, t);
    mpz_set_ui(t, f.p[i]);
    mpz_mul(t, t, t);
    mpz_sub_ui(t, t, 1);
    mpz_mul(G, G, t);
  }
  mpz_mul(N, T, e1);
  e_mod(eG, qc, G);
  e_mod(eN, qc, N);
  mpz_add_ui(A, eN, 1);
  pell(chi, psi, A, eG, N);
  if (!mpz_divisible_p(psi, e1) || !mpz_divisible_p(eN, e1))
    ok = 0;
  mpz_divexact(psi, psi, e1);
  mpz_divexact(t, eN, e1);
  if (ok && !mpz_invert(t, t, T))
    ok = 0;
  mpz_mul(aT, psi, t);
  mpz_sub_ui(aT, aT, 1);
  mpz_mod(aT, aT, T);
  mpz_mod(oM, chi, Mz);
  mpz_clears(T, N, G, e1, pw, r, eG, eN, A, chi, psi, t, Mz, NULL);
  return ok;
}

void pg26_init(pg26_t *w)
{
  int i;
  memset(w, 0, sizeof *w);
  for (i = 0; i < PG26_VARS; i++)
    mpz_init(w->v[i]);
  for (i = 0; i < PG26_EQS; i++)
    mpz_init(w->br[i]);
  mpz_init(w->value);
}

void pg26_clear(pg26_t *w)
{
  int i;
  for (i = 0; i < PG26_VARS; i++)
    mpz_clear(w->v[i]);
  for (i = 0; i < PG26_EQS; i++)
    mpz_clear(w->br[i]);
  mpz_clear(w->value);
}

static int fits(const pg26_t *w, pg26_size s)
{
  return s.h == 0 || (s.h == 1 && s.x <= (double)w->limit);
}

static void set_exact(pg26_t *w, int ch, const mpz_t val)
{
  mpz_set(w->v[V(ch)], val);
  w->known[V(ch)] = PG26_EXACT;
  w->size[V(ch)] = sz_mpz(val);
}

/* q = num / den exactly; returns 0 if den does not divide num */
static int divexact(mpz_t q, const mpz_t num, const mpz_t den)
{
  if (!mpz_sgn(den) || !mpz_divisible_p(num, den))
    return 0;
  mpz_divexact(q, num, den);
  return 1;
}

static int bad(const char *what, unsigned long k)
{
  fprintf(stderr, "primegen26: k=%lu: %s\n", k, what);
  return 0;
}

/* S = sum_{lo<=i<hi} C(n,i) p^(i-lo) and P = p^(hi-lo), halving the
 * range so that the multiplications are balanced */
static void binsum(mpz_t S, mpz_t P, const mpz_t n, const mpz_t p,
                   unsigned long lo, unsigned long hi)
{
  mpz_t S2, P2;
  unsigned long mid;

  if (hi - lo == 1) {
    mpz_bin_ui(S, n, lo);
    mpz_set(P, p);
    return;
  }
  mid = lo + (hi - lo) / 2;
  mpz_inits(S2, P2, NULL);
  binsum(S, P, n, p, lo, mid);
  binsum(S2, P2, n, p, mid, hi);
  mpz_addmul(S, P, S2);
  mpz_mul(P, P, P2);
  mpz_clears(S2, P2, NULL);
}

/* exact values, as far as the limit allows; returns 0 on a failed check */
static int build_exact(pg26_t *w, mpz_t fact, mpz_t r0)
{
  unsigned long K = w->k + 1;
  mpz_t t, u, chi, psi;
  int ok = 1;
#define E(ch) (w->known[V(ch)] == PG26_EXACT)
#define Z(ch) w->v[V(ch)]

  mpz_inits(t, u, chi, psi, NULL);

  /* g from Wilson's theorem: K! + 1 = (g + 1)(K + 1) if K + 1 is prime;
   * otherwise the nearest g below, which leaves B2 nonzero */
  mpz_fac_ui(fact, K);
  mpz_add_ui(t, fact, 1);
  w->prime = mpz_divisible_ui_p(t, K + 1);
  if (w->prime) {
    mpz_divexact_ui(t, t, K + 1);
    mpz_sub_ui(t, t, 1);
  } else {
    mpz_sub_ui(t, fact, K);
    mpz_fdiv_q_ui(t, t, K + 1);
  }
  set_exact(w, 'g', t);
  mpz_set_ui(t, w->k);
  set_exact(w, 'k', t);

  /* f, n: Lemma 2.3 with e = 2K at the smallest index 2K */
  pell_ui(chi, psi, 2 * K + 1, 2 * K);
  set_exact(w, 'f', chi);
  if (!mpz_divisible_ui_p(psi, 2 * K))
    ok = bad("2K does not divide psi_{2K+1}(2K)", w->k);
  mpz_divexact_ui(t, psi, 2 * K);
  mpz_sub_ui(t, t, 1);
  set_exact(w, 'n', t);

  /* p, z, and h + j = q mod z, which is sum_{i<=K} C(n,i) p^i: the
   * terms of (p+1)^n from p^(K+1) on are multiples of z */
  mpz_add_ui(t, Z('n'), 1);
  mpz_pow_ui(t, t, K);
  set_exact(w, 'p', t);
  mpz_pow_ui(t, Z('p'), K + 1);
  set_exact(w, 'z', t);
  binsum(r0, t, Z('n'), Z('p'), 0, K + 1);
  mpz_mul(t, fact, r0);
  mpz_sub(t, Z('z'), t);
  set_exact(w, 'h', t);
  mpz_sub(t, r0, Z('h'));
  set_exact(w, 'j', t);
  if (mpz_sgn(Z('h')) < 0 || mpz_sgn(Z('j')) < 0)
    ok = bad("h or j negative (Lemma 2.10)", w->k);

  /* q, w, e */
  mpz_add_ui(t, Z('p'), 1);
  w->size[V('q')] = sz_pow(sz_mpz(t), sz_mpz(Z('n')));
  if (fits(w, w->size[V('q')])) {
    mpz_pow_ui(t, t, mpz_get_ui(Z('n')));
    set_exact(w, 'q', t);
    mpz_sub(t, Z('q'), r0);
    if (!divexact(t, t, Z('z')))
      ok = bad("z does not divide q - (h+j)", w->k);
    set_exact(w, 'w', t);
    mpz_add(t, Z('p'), Z('q'));
    mpz_add(t, t, Z('z'));
    mpz_addmul_ui(t, Z('n'), 2);
    set_exact(w, 'e', t);
  } else {
    w->size[V('w')] = sz_div(w->size[V('q')], w->size[V('z')]);
    w->size[V('e')] = sz_add(w->size[V('q')], w->size[V('z')]);
  }

  /* a, o */
  {
    pg26_size e = w->size[V('e')], e1 = sz_add(e, sz_num(1));
    w->size[V('o')] = sz_chi(e1, e);
    w->size[V('a')] = sz_div(sz_psi(e1, e), e);
  }
  if (E('e') && fits(w, w->size[V('o')])) {
    mpz_add_ui(t, Z('e'), 1);
    pell(chi, psi, t, Z('e'), NULL);
    set_exact(w, 'o', chi);
    if (!divexact(t, psi, Z('e')))
      ok = bad("e does not divide psi_{e+1}(e)", w->k);
    mpz_sub_ui(t, t, 1);
    set_exact(w, 'a', t);
  }

  /* y, x, l, m */
  {
    pg26_size a = w->size[V('a')], n = w->size[V('n')];
    w->size[V('y')] = sz_psi(a, n);
    w->size[V('x')] = sz_chi(a, n);
    w->size[V('l')] = sz_psi(a, sz_num(K));
    w->size[V('m')] = sz_chi(a, sz_num(K));
  }
  if (E('a') && fits(w, w->size[V('x')])) {
    pell(chi, psi, Z('a'), Z('n'), NULL);
    set_exact(w, 'x', chi);
    set_exact(w, 'y', psi);
  }
  if (E('a') && fits(w, w->size[V('m')])) {
    mpz_set_ui(t, K);
    pell(chi, psi, Z('a'), t, NULL);
    set_exact(w, 'm', chi);
    set_exact(w, 'l', psi);
  }

  /* i = (l - K) / (a - 1), v = y - n - l. Since chi_a(j) = a psi_a(j)
   * - psi_a(j-1), the quotients i, b, t are about (2a)^(K-2) and s
   * about (2a)^(n-2): far smaller than l, m, x, y */
  {
    pg26_size a2 = sz_mul(w->size[V('a')], sz_num(2));
    pg26_size small = sz_pow(a2, sz_num(K > 2 ? K - 2 : 0));
    w->size[V('i')] = sz_mul(small, sz_num(2));
    w->size[V('b')] = small;
    w->size[V('t')] = sz_mul(small, w->size[V('p')]);
    w->size[V('s')] = sz_div(w->size[V('y')], a2);
  }
  if (K == 2 && !E('i')) {
    /* then l = 2a, m = 2a^2 - 1 and p = (n+1)^2 give i = 2, b = 1 and
     * t = p whatever a is */
    mpz_set_ui(t, 2);
    set_exact(w, 'i', t);
    mpz_set_ui(t, 1);
    set_exact(w, 'b', t);
    set_exact(w, 't', Z('p'));
  }
  w->size[V('v')] = w->size[V('y')];
  if (E('l')) {
    mpz_sub_ui(t, Z('l'), K);
    mpz_sub_ui(u, Z('a'), 1);
    if (!divexact(t, t, u))
      ok = bad("a - 1 does not divide l - K", w->k);
    set_exact(w, 'i', t);
  }
  if (E('y') && E('l')) {
    mpz_sub(t, Z('y'), Z('n'));
    mpz_sub(t, t, Z('l'));
    set_exact(w, 'v', t);
    if (mpz_sgn(t) < 0)
      ok = bad("v negative", w->k);
  }

  /* b, s, t: the quotients of Lemma 2.4 */
  if (E('m') && E('l')) {         /* b */
    mpz_add_ui(u, Z('n'), 1);
    mpz_mul(t, Z('a'), u);
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, u, u);
    mpz_sub_ui(t, t, 1);
    mpz_sub(u, Z('a'), Z('n'));
    mpz_sub_ui(u, u, 1);
    mpz_mul(u, u, Z('l'));
    mpz_add(u, u, Z('p'));
    mpz_sub(u, Z('m'), u);
    if (!divexact(u, u, t) || mpz_sgn(u) < 0)
      ok = bad("b is not a whole number", w->k);
    set_exact(w, 'b', u);
  }
  if (E('x') && E('q')) {         /* s */
    mpz_add_ui(u, Z('p'), 1);
    mpz_mul(t, Z('a'), u);
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, u, u);
    mpz_sub_ui(t, t, 1);
    mpz_sub(u, Z('a'), Z('p'));
    mpz_sub_ui(u, u, 1);
    mpz_mul(u, u, Z('y'));
    mpz_add(u, u, Z('q'));
    mpz_sub(u, Z('x'), u);
    if (!divexact(u, u, t) || mpz_sgn(u) < 0)
      ok = bad("s is not a whole number", w->k);
    set_exact(w, 's', u);
  }
  if (E('m') && E('l')) {         /* t */
    mpz_mul(t, Z('a'), Z('p'));
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, Z('p'), Z('p'));
    mpz_sub_ui(t, t, 1);
    mpz_sub(u, Z('a'), Z('p'));
    mpz_mul(u, u, Z('l'));
    mpz_sub(u, Z('m'), u);
    mpz_mul(u, u, Z('p'));
    mpz_sub(u, u, Z('z'));
    if (!divexact(u, u, t) || mpz_sgn(u) < 0)
      ok = bad("t is not a whole number", w->k);
    set_exact(w, 't', u);
  }

  /* u, r, c, d: never small enough, only their sizes */
  {
    pg26_size a = w->size[V('a')], n = w->size[V('n')], two = sz_num(2);
    pg26_size n2 = sz_mul(two, n);
    pg26_size J = sz_mul(n2, sz_psi(a, n2));
    pg26_size u2, B;
    w->size[V('u')] = sz_chi(a, J);
    w->size[V('r')] = sz_div(sz_psi(a, J), w->size[V('y')]);
    u2 = sz_mul(w->size[V('u')], w->size[V('u')]);
    B = sz_mul(u2, u2);
    w->size[V('c')] = sz_div(sz_chi(B, n), w->size[V('u')]);
    w->size[V('d')] = sz_div(sz_psi(B, n), w->size[V('y')]);
  }
  mpz_clears(t, u, chi, psi, NULL);
#undef E
#undef Z
  return ok;
}

/* every variable modulo the prime M; returns 0 if M is unlucky (a
 * needed inverse does not exist) or a check fails */
static int build_mod(pg26_t *w, uint64_t M, mpz_t r0,
                     mpz_t R[PG26_VARS])
{
  unsigned long K = w->k + 1;
  mpz_t Mz, T, t, u, chi, psi, aT, J, B;
  qctx qc;
  int i, ok = 0;
#define E(ch) (w->known[V(ch)] == PG26_EXACT)
#define Z(ch) w->v[V(ch)]
#define Rm(ch) R[V(ch)]
#define INV(x) if (!mpz_invert(x, x, Mz)) goto out

  mpz_inits(Mz, T, t, u, chi, psi, aT, J, B, NULL);
  mpz_import(Mz, 1, 1, sizeof M, 0, 0, &M);
  mpz_mul(T, Mz, Mz);
  mpz_sub_ui(T, T, 1);
  mpz_mul(T, T, Mz);
  for (i = 0; i < PG26_VARS; i++)
    mpz_mod(R[i], w->v[i], Mz);

  qc.n = &Z('n');
  qc.p = &Z('p');
  qc.z = &Z('z');
  qc.q = E('q') ? &Z('q') : NULL;

  if (!E('q')) {
    q_mod(Rm('q'), &qc, Mz);
    e_mod(Rm('e'), &qc, Mz);
    mpz_sub(Rm('w'), Rm('q'), r0);
    mpz_mod(t, Z('z'), Mz);
    INV(t);
    mpz_mul(Rm('w'), Rm('w'), t);
    mpz_mod(Rm('w'), Rm('w'), Mz);
  }

  /* a mod T, o mod M */
  if (E('a'))
    mpz_mod(aT, Z('a'), T);
  else if (!a_mod_t(aT, Rm('o'), M, &qc))
    goto out;
  mpz_mod(Rm('a'), aT, Mz);

  /* y, x, l, m, i, v */
  if (!E('x'))
    pell(Rm('x'), Rm('y'), Rm('a'), Z('n'), Mz);
  if (!E('m')) {
    mpz_set_ui(t, K);
    pell(Rm('m'), Rm('l'), Rm('a'), t, Mz);
  }
  if (!E('i')) {
    mpz_sub_ui(t, Rm('a'), 1);
    INV(t);
    mpz_sub_ui(u, Rm('l'), K);
    mpz_mul(Rm('i'), u, t);
    mpz_mod(Rm('i'), Rm('i'), Mz);
  }
  if (!E('v')) {
    mpz_sub(t, Rm('y'), Rm('n'));
    mpz_sub(t, t, Rm('l'));
    mpz_mod(Rm('v'), t, Mz);
  }

  /* b, s, t */
  if (!E('b')) {
    mpz_add_ui(u, Rm('n'), 1);
    mpz_mul(t, Rm('a'), u);
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, u, u);
    mpz_sub_ui(t, t, 1);
    mpz_mod(t, t, Mz);
    INV(t);
    mpz_sub(u, Rm('a'), Rm('n'));
    mpz_sub_ui(u, u, 1);
    mpz_mul(u, u, Rm('l'));
    mpz_add(u, u, Rm('p'));
    mpz_sub(u, Rm('m'), u);
    mpz_mul(u, u, t);
    mpz_mod(Rm('b'), u, Mz);
  }
  if (!E('s')) {
    mpz_add_ui(u, Rm('p'), 1);
    mpz_mul(t, Rm('a'), u);
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, u, u);
    mpz_sub_ui(t, t, 1);
    mpz_mod(t, t, Mz);
    INV(t);
    mpz_sub(u, Rm('a'), Rm('p'));
    mpz_sub_ui(u, u, 1);
    mpz_mul(u, u, Rm('y'));
    mpz_add(u, u, Rm('q'));
    mpz_sub(u, Rm('x'), u);
    mpz_mul(u, u, t);
    mpz_mod(Rm('s'), u, Mz);
  }
  if (!E('t')) {
    mpz_mul(t, Rm('a'), Rm('p'));
    mpz_mul_2exp(t, t, 1);
    mpz_submul(t, Rm('p'), Rm('p'));
    mpz_sub_ui(t, t, 1);
    mpz_mod(t, t, Mz);
    INV(t);
    mpz_sub(u, Rm('a'), Rm('p'));
    mpz_mul(u, u, Rm('l'));
    mpz_sub(u, Rm('m'), u);
    mpz_mul(u, u, Rm('p'));
    mpz_sub(u, u, Rm('z'));
    mpz_mul(u, u, t);
    mpz_mod(Rm('t'), u, Mz);
  }

  /* u, r: J = 2n psi_a(2n) is needed mod |SL2(Z/M)| = T */
  mpz_mul_2exp(t, Z('n'), 1);
  pell(NULL, psi, aT, t, T);
  mpz_mul(J, psi, t);
  mpz_mod(J, J, T);
  pell(Rm('u'), psi, Rm('a'), J, Mz);
  mpz_mul(t, Rm('y'), Rm('y'));
  mpz_mul_2exp(t, t, 2);
  mpz_mod(t, t, Mz);
  INV(t);
  mpz_mul(Rm('r'), psi, t);
  mpz_mod(Rm('r'), Rm('r'), Mz);

  /* c, d: B = a + u^2(u^2 - a), x + cu = chi_B(n), n + 4dy = psi_B(n) */
  mpz_mul(t, Rm('u'), Rm('u'));
  mpz_sub(u, t, Rm('a'));
  mpz_mul(B, t, u);
  mpz_add(B, B, Rm('a'));
  mpz_mod(B, B, Mz);
  pell(chi, psi, B, Z('n'), Mz);
  mpz_set(t, Rm('u'));
  INV(t);
  mpz_sub(u, chi, Rm('x'));
  mpz_mul(u, u, t);
  mpz_mod(Rm('c'), u, Mz);
  mpz_mul_2exp(t, Rm('y'), 2);
  mpz_mod(t, t, Mz);
  INV(t);
  mpz_sub(u, psi, Rm('n'));
  mpz_mul(u, u, t);
  mpz_mod(Rm('d'), u, Mz);

  ok = 1;
out:
  mpz_clears(Mz, T, t, u, chi, psi, aT, J, B, NULL);
#undef E
#undef Z
#undef Rm
#undef INV
  return ok;
}

static uint64_t random_prime62(gmp_randstate_t rs)
{
  mpz_t z;
  uint64_t m = 0;
  mpz_init(z);
  do {
    mpz_urandomb(z, rs, 62);
    mpz_setbit(z, 61);
    mpz_nextprime(z, z);
  } while (mpz_sizeinbase(z, 2) > 62);
  mpz_export(&m, NULL, 1, sizeof m, 0, 0, z);
  mpz_clear(z);
  return m;
}

int primegen26(mpz_t prime, unsigned long k, unsigned long limit,
               pg26_t *w)
{
  unsigned long K = k + 1;
  mpz_t fact, r0, Mz, tmp, R[PG26_VARS], brm[PG26_EQS], sum;
  gmp_randstate_t rs;
  pg26_size zs;
  int i, j, tries, ok;

  for (i = 0; i < PG26_VARS; i++) {
    w->known[i] = PG26_NONE;
    mpz_set_ui(w->v[i], 0);
    w->size[i] = sz_num(0);
  }
  for (i = 0; i < PG26_EQS; i++) {
    w->eq[i] = PG26_NONE;
    w->eqzero[i] = 0;
    mpz_set_ui(w->br[i], 0);
  }
  w->k = k;
  w->limit = limit;
  w->nmod = 0;
  w->built = 0;
  w->exactvalue = 0;
  mpz_set_ui(w->value, 0);

  /* z = p^(K+1) = (n+1)^(K(K+1)) must fit: about 2 K^3 log2(4K) bits */
  {
    mpz_t chi, psi;
    mpz_inits(chi, psi, NULL);
    pell_ui(chi, psi, 2 * K + 1, 2 * K);
    mpz_divexact_ui(psi, psi, 2 * K);
    zs = sz_pow(sz_mpz(psi), sz_num((double)K * (K + 1)));
    mpz_clears(chi, psi, NULL);
  }
  if (!fits(w, zs)) {
    w->size[V('z')] = zs;
    mpz_set_ui(prime, 0);
    return -1;
  }

  mpz_inits(fact, r0, Mz, tmp, sum, NULL);
  for (i = 0; i < PG26_VARS; i++)
    mpz_init(R[i]);
  for (i = 0; i < PG26_EQS; i++)
    mpz_init(brm[i]);

  ok = build_exact(w, fact, r0);
  w->built = 1;

  /* the same witness modulo a few random 62 bit primes */
  {
    int modzero[PG26_EQS];
    uint32_t exact = 0;

    for (i = 0; i < PG26_EQS; i++)
      modzero[i] = 1;
    gmp_randinit_default(rs);
    gmp_randseed_ui(rs, 0x26u + 2654435761u * k);
    for (tries = 0; w->nmod < PG26_MODS && tries < 4 * PG26_MODS; tries++) {
      uint64_t M = random_prime62(rs);
      int m;
      if (!build_mod(w, M, r0, R))
        continue;
      m = w->nmod++;
      w->mod[m] = M;
      mpz_import(Mz, 1, 1, sizeof M, 0, 0, &M);
      for (i = 0; i < PG26_VARS; i++)
        w->res[m][i] = mpz_get_ui(R[i]);
      pg26_brackets(brm, R, Mz);
      for (i = 0; i < PG26_EQS; i++)
        if (mpz_sgn(brm[i]))
          modzero[i] = 0;
      pg26_eval(tmp, R, Mz);
      w->valmod[m] = mpz_get_ui(tmp);
    }
    gmp_randclear(rs);

    for (i = 0; i < PG26_VARS; i++)
      if (w->known[i] == PG26_EXACT)
        exact |= 1u << i;
      else if (w->nmod)
        w->known[i] = PG26_MOD;

    /* exact brackets where every variable is exact; the value takes the
     * others as 0, which they are by the theorem and modulo every M */
    mpz_set_ui(sum, 1);
    w->exactvalue = w->nmod > 0;
    for (i = 0; i < PG26_EQS; i++) {
      if (!(pg26_uses[i] & ~exact)) {
        bracket(i, w->br[i], w->v, NULL);
        w->eq[i] = PG26_EXACT;
        w->eqzero[i] = !mpz_sgn(w->br[i]);
        mpz_submul(sum, w->br[i], w->br[i]);
        if (w->nmod && w->eqzero[i] != modzero[i])
          ok = bad("exact bracket and its residue disagree", k);
      } else if (w->nmod) {
        w->eq[i] = PG26_MOD;
        w->eqzero[i] = modzero[i];
        if (!modzero[i])
          w->exactvalue = 0, ok = bad("a bracket is not 0 modulo M", k);
      }
    }
    mpz_add_ui(w->value, w->v[V('k')], 2);
    mpz_mul(w->value, w->value, sum);
    for (j = 0; j < w->nmod; j++) {
      mpz_import(Mz, 1, 1, sizeof w->mod[j], 0, 0, &w->mod[j]);
      mpz_mod(tmp, w->value, Mz);
      if (mpz_cmp_ui(tmp, w->valmod[j]))
        ok = bad("P mod M disagrees with the exact value", k);
    }
    if (!w->nmod)
      ok = bad("no check prime worked", k);
  }
  mpz_set(prime, w->value);

  mpz_clears(fact, r0, Mz, tmp, sum, NULL);
  for (i = 0; i < PG26_VARS; i++)
    mpz_clear(R[i]);
  for (i = 0; i < PG26_EQS; i++)
    mpz_clear(brm[i]);
  if (!ok)
    return -2;
  return w->prime && mpz_cmp_ui(w->value, k + 2) == 0;
}

/* ------------------------------------------------------------------ */
/* self test                                                            */

static int check(int verbose, int cond, const char *what)
{
  if (verbose || !cond)
    printf("%s  %s\n", cond ? "ok  " : "FAIL", what);
  return !cond;
}

int pg26_selftest(int verbose)
{
  /* Zheng (2021), the prime 2 (K = 1) */
  static const struct { char ch; const char *val; } zheng[] = {
    { 'a', "7901690358098896161685556879749949186326380713409290912" },
    { 'b', "0" }, { 'e', "32" }, { 'f', "17" }, { 'g', "0" }, { 'h', "2" },
    { 'i', "0" }, { 'j', "5" }, { 'k', "0" }, { 'l', "1" }, { 'n', "2" },
    { 'o', "8340353015645794683299462704812268882126086134656108363777" },
    { 'p', "3" }, { 'q', "16" }, { 's', "1" }, { 't', "0" }, { 'w', "1" },
    { 'z', "9" },
  };
  pg26_t w;
  mpz_t val, t, u, aT, oM, T, Mz, chi, psi, chi2, psi2, A, J;
  gmp_randstate_t rs;
  char msg[160];
  int fails = 0, i, r, all;
  unsigned long k;

  pg26_init(&w);
  mpz_inits(val, t, u, aT, oM, T, Mz, chi, psi, chi2, psi2, A, J, NULL);

  r = primegen26(val, 0, 1ul << 26, &w);
  fails += check(verbose, r == 1 && mpz_cmp_ui(val, 2) == 0,
                 "primegen26(k=0) is 2");
  for (i = 0; i < (int)(sizeof zheng / sizeof zheng[0]); i++) {
    mpz_set_str(t, zheng[i].val, 10);
    snprintf(msg, sizeof msg, "%c = %s (Zheng)", zheng[i].ch, zheng[i].val);
    fails += check(verbose, w.known[V(zheng[i].ch)] == PG26_EXACT &&
                   !mpz_cmp(t, w.v[V(zheng[i].ch)]), msg);
  }
  mpz_mul(t, w.v[V('a')], w.v[V('a')]);   /* m = a, x = 2a^2 - 1 */
  mpz_mul_2exp(t, t, 1);
  mpz_sub_ui(t, t, 1);
  mpz_mul_2exp(u, w.v[V('a')], 1);
  fails += check(verbose, !mpz_cmp(w.v[V('m')], w.v[V('a')]) &&
                 !mpz_cmp(w.v[V('x')], t) && !mpz_cmp(w.v[V('y')], u),
                 "m = a, x = 2a^2 - 1, y = 2a (Zheng)");
  all = 1;
  for (i = 0; i < PG26_EQS; i++)
    if (i != 6 && i != 7)
      all &= w.eq[i] == PG26_EXACT && w.eqzero[i];
  fails += check(verbose, all && w.eqzero[6] && w.eqzero[7],
                 "prime 2: B1-B6, B9-B14 exactly 0, B7 B8 0 mod M");

  /* a mod T without knowing e, against the exact a */
  {
    qctx qc = { &w.v[V('n')], &w.v[V('p')], &w.v[V('z')], NULL };
    all = 1;
    for (i = 0; i < w.nmod; i++) {
      uint64_t M = w.mod[i];
      mpz_import(Mz, 1, 1, sizeof M, 0, 0, &M);
      mpz_mul(T, Mz, Mz);
      mpz_sub_ui(T, T, 1);
      mpz_mul(T, T, Mz);
      all &= a_mod_t(aT, oM, M, &qc);
      mpz_mod(t, w.v[V('a')], T);
      mpz_mod(u, w.v[V('o')], Mz);
      all &= !mpz_cmp(t, aT) && !mpz_cmp(u, oM);
    }
    fails += check(verbose, all && w.nmod == PG26_MODS,
                   "a mod M(M^2-1) and o mod M through the tower");
  }

  /* reducing a Pell index modulo M(M^2-1) */
  gmp_randinit_default(rs);
  gmp_randseed_ui(rs, 26);
  all = 1;
  for (i = 0; i < 20; i++) {
    uint64_t M = random_prime62(rs) >> (i % 3 ? 40 : 0);
    mpz_import(Mz, 1, 1, sizeof M, 0, 0, &M);
    if (!mpz_probab_prime_p(Mz, 30))
      mpz_nextprime(Mz, Mz);
    mpz_mul(T, Mz, Mz);
    mpz_sub_ui(T, T, 1);
    mpz_mul(T, T, Mz);
    mpz_urandomb(A, rs, 70);
    if (i % 4 == 0)       /* A^2 = 1 mod M: the parabolic case */
      mpz_set_ui(A, 1), mpz_add(A, A, Mz);
    mpz_urandomm(J, rs, T);
    mpz_mul_ui(J, J, 1 + i);
    mpz_add_ui(J, J, i);
    pell(chi, psi, A, J, Mz);
    mpz_mod(t, J, T);
    pell(chi2, psi2, A, t, Mz);
    all &= !mpz_cmp(chi, chi2) && !mpz_cmp(psi, psi2);
  }
  gmp_randclear(rs);
  fails += check(verbose, all, "Pell index reduced mod M(M^2-1)");

  /* primes and composites up to 60 */
  all = 1;
  for (k = 0; k + 2 <= 60; k++) {
    mpz_set_ui(t, k + 2);
    r = primegen26(val, k, 1ul << 24, &w);
    if (mpz_probab_prime_p(t, 30))
      all &= r == 1 && !mpz_cmp(val, t);
    else
      all &= r == 0 && mpz_sgn(val) < 0 && !w.eqzero[1];
  }
  fails += check(verbose, all, "2..60: value k+2 exactly for the primes, "
                 "negative for the rest");

  mpz_clears(val, t, u, aT, oM, T, Mz, chi, psi, chi2, psi2, A, J, NULL);
  pg26_clear(&w);
  return fails;
}
