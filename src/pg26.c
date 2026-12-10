/* pg26.c - primegen26: primes as values of the 26 variable polynomial.
 *
 *   ./primegen26 [-v] [-b bits] [[from] to]
 *   ./primegen26 -w N [-b bits]
 *   ./primegen26 -e a b c ... z
 *   ./primegen26 -r count [-x max]
 *   ./primegen26 -t
 *
 * With no option it builds, for every N from `from` to `to` (default 2
 * to 100), the point of the 26 variables that the Jones-Sato-Wada-Wiens
 * proof gives for N, evaluates the polynomial there, and prints the
 * value when it is positive: exactly the primes. -v prints a line for
 * every N, composites (whose value is negative) included.
 *
 * -w N shows the 26 numbers and 14 brackets of the point for N.
 * -e evaluates the polynomial exactly at 26 numbers given in decimal.
 * -r evaluates it at count random points with every variable from 0 to
 *    max (default 25), to show how rare a positive value is.
 * -b is the largest number computed exactly, in bits (default 2^26, and
 *    -b 26 also means 2^26); it also bounds N, since z = p^(K+1) has
 *    about 2 K^3 log2(4K) bits (N = 154 is the last N under 2^26).
 * -t runs the self test.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "primegen26.h"

static const char *eqtext[PG26_EQS] = {
  "wz + h + j - q",
  "(gk + 2g + k + 1)(h + j) + h - z",
  "2n + p + q + z - e",
  "16(k+1)^3 (k+2) (n+1)^2 + 1 - f^2",
  "e^3 (e+2) (a+1)^2 + 1 - o^2",
  "(a^2-1) y^2 + 1 - x^2",
  "16 r^2 y^4 (a^2-1) + 1 - u^2",
  "((a + u^2(u^2-a))^2 - 1)(n + 4dy)^2 + 1 - (x + cu)^2",
  "n + l + v - y",
  "(a^2-1) l^2 + 1 - m^2",
  "ai + k + 1 - l - i",
  "p + l(a-n-1) + b(2an + 2a - n^2 - 2n - 2) - m",
  "q + y(a-p-1) + s(2ap + 2a - p^2 - 2p - 2) - x",
  "z + pl(a-p) + t(2ap - p^2 - 1) - pm",
};

static void usage(void)
{
  fprintf(stderr,
          "usage: primegen26 [-v] [-b bits] [[from] to]\n"
          "       primegen26 -w N [-b bits]\n"
          "       primegen26 -e a b c ... z\n"
          "       primegen26 -r count [-x max]\n"
          "       primegen26 -t\n");
  exit(2);
}

static unsigned long number(const char *s)
{
  char *end;
  unsigned long v;

  if (!strncmp(s, "2^", 2)) {
    v = strtoul(s + 2, &end, 10);
    if (*end || v > 40)
      usage();
    return 1ul << v;
  }
  v = strtoul(s, &end, 10);
  if (*end || end == s)
    usage();
  return v;
}

/* a number in decimal, its middle cut out when it is long */
static void print_mpz(const mpz_t z, int width)
{
  static char buf[1 << 21];
  pg26_mpz_str(buf, sizeof buf, z, width);
  fputs(buf, stdout);
}

static double now(void)
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static int list(unsigned long from, unsigned long to, unsigned long bits,
                int verbose)
{
  pg26_t w;
  mpz_t val, n;
  unsigned long N;
  int r, found = 0, status = 0;

  if (from < 2)
    from = 2;
  pg26_init(&w);
  mpz_inits(val, n, NULL);
  if (verbose)
    printf("%6s  %-9s %-6s %-7s %-22s %s\n", "N", "", "exact", "mod M",
           "size of u", "value");
  for (N = from; N <= to; N++) {
    double t0 = now();
    char big[64];
    int i, nexact = 0, nmod = 0;

    r = primegen26(val, N - 2, bits, &w);
    if (r == -1) {
      pg26_size_str(big, sizeof big, w.size['z' - 'a']);
      fprintf(stderr, "primegen26: stopping at %lu: z would be about %s, "
              "over the limit of %lu bits (-b)\n", N, big, bits);
      break;
    }
    if (r == -2)
      status = 1;
    mpz_set_ui(n, N);
    if (r == 1 && !mpz_probab_prime_p(n, 30)) {
      fprintf(stderr, "primegen26: %lu is not prime!\n", N);
      status = 1;
    }
    if (r == 0 && mpz_probab_prime_p(n, 30)) {
      fprintf(stderr, "primegen26: missed the prime %lu!\n", N);
      status = 1;
    }
    found += r == 1;
    if (!verbose) {
      if (r == 1) {
        print_mpz(val, 1 << 20);
        putchar('\n');
        fflush(stdout);
      }
      continue;
    }
    for (i = 0; i < PG26_EQS; i++) {
      nexact += w.eq[i] == PG26_EXACT;
      nmod += w.eq[i] == PG26_MOD;
    }
    pg26_size_str(big, sizeof big, w.size['u' - 'a']);
    printf("%6lu  %-9s %2d/14  %2d x %d  %-22s ", N,
           r == 1 ? "prime" : r == 0 ? "composite" : "ERROR",
           nexact, nmod, w.nmod, big);
    print_mpz(val, 40);
    printf("  (%.2fs)\n", now() - t0);
    fflush(stdout);
  }
  if (verbose)
    printf("%d primes\n", found);
  mpz_clears(val, n, NULL);
  pg26_clear(&w);
  return status;
}

static int show(unsigned long N, unsigned long bits)
{
  pg26_t w;
  mpz_t val;
  int i, j, r;
  char buf[64];

  if (N < 2)
    usage();
  pg26_init(&w);
  mpz_init(val);
  r = primegen26(val, N - 2, bits, &w);
  if (r == -1) {
    pg26_size_str(buf, sizeof buf, w.size['z' - 'a']);
    printf("N = %lu: z alone would be about %s, over the limit of %lu "
           "bits (-b)\n", N, buf, bits);
    pg26_clear(&w);
    mpz_clear(val);
    return 1;
  }
  printf("N = %lu, k = %lu: %s\n\n", N, N - 2,
         w.prime ? "prime" : "not prime: no whole number g makes "
         "(N-1)! + 1 = N(g + 1)");
  printf("check primes M:");
  for (j = 0; j < w.nmod; j++)
    printf(" %llu", (unsigned long long)w.mod[j]);
  printf("\n\n");
  for (i = 0; i < PG26_VARS; i++) {
    pg26_size_str(buf, sizeof buf, w.size[i]);
    printf("  %c  ", 'a' + i);
    if (w.known[i] == PG26_EXACT) {
      print_mpz(w.v[i], 60);
      if (mpz_sizeinbase(w.v[i], 10) > 60)
        printf("  ~ %s", buf);
    } else {
      printf("~ %-26s = %llu mod M1", buf,
             (unsigned long long)w.res[0][i]);
    }
    putchar('\n');
  }
  printf("\n");
  for (i = 0; i < PG26_EQS; i++) {
    printf("  B%-2d %-52s ", i + 1, eqtext[i]);
    if (w.eq[i] == PG26_EXACT && w.eqzero[i])
      printf("= 0\n");
    else if (w.eq[i] == PG26_EXACT) {
      printf("= ");
      print_mpz(w.br[i], 30);
      putchar('\n');
    } else
      printf("%s mod M (x%d)\n", w.eqzero[i] ? "= 0" : "!= 0", w.nmod);
  }
  printf("\n  P = (k+2)(1 - B1^2 - ... - B14^2) = ");
  print_mpz(val, 70);
  printf("\n");
  if (r == 1)
    printf("\n  %lu is prime (GMP agrees: %s)\n", N,
           mpz_probab_prime_p(val, 30) ? "yes" : "NO");
  pg26_clear(&w);
  mpz_clear(val);
  return r < 0;
}

static int eval(char **arg)
{
  mpz_t v[PG26_VARS], val;
  int i;

  for (i = 0; i < PG26_VARS; i++)
    if (mpz_init_set_str(v[i], arg[i], 10) || mpz_sgn(v[i]) < 0) {
      fprintf(stderr, "primegen26: %c: not a nonnegative integer\n",
              'a' + i);
      return 2;
    }
  mpz_init(val);
  pg26_eval(val, v, NULL);
  print_mpz(val, 1 << 20);
  putchar('\n');
  for (i = 0; i < PG26_VARS; i++)
    mpz_clear(v[i]);
  mpz_clear(val);
  return 0;
}

static int randomly(unsigned long count, unsigned long max)
{
  mpz_t v[PG26_VARS], val, best;
  gmp_randstate_t rs;
  unsigned long c, pos = 0, zero = 0;
  int i;

  gmp_randinit_default(rs);
  gmp_randseed_ui(rs, (unsigned long)time(NULL));
  for (i = 0; i < PG26_VARS; i++)
    mpz_init(v[i]);
  mpz_inits(val, best, NULL);
  for (c = 0; c < count; c++) {
    for (i = 0; i < PG26_VARS; i++)
      mpz_set_ui(v[i], gmp_urandomm_ui(rs, max + 1));
    pg26_eval(val, v, NULL);
    if (c == 0 || mpz_cmp(val, best) > 0)
      mpz_set(best, val);
    if (mpz_sgn(val) > 0) {
      pos++;
      printf("positive: ");
      print_mpz(val, 60);
      printf(" at");
      for (i = 0; i < PG26_VARS; i++)
        gmp_printf(" %Zd", v[i]);
      putchar('\n');
    }
    zero += !mpz_sgn(val);
  }
  printf("%lu random points with a..z in 0..%lu: %lu positive, %lu zero, "
         "%lu negative; the largest value was ", count, max, pos, zero,
         count - pos - zero);
  print_mpz(best, 40);
  putchar('\n');
  for (i = 0; i < PG26_VARS; i++)
    mpz_clear(v[i]);
  mpz_clears(val, best, NULL);
  gmp_randclear(rs);
  return 0;
}

int main(int argc, char **argv)
{
  unsigned long bits = 1ul << 26, from = 2, to = 100, max = 25, count = 0;
  unsigned long showN = 0;
  int verbose = 0, i, mode = 0;

  for (i = 1; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
    const char *o = argv[i] + 1;
    if (!strcmp(o, "v"))
      verbose = 1;
    else if (!strcmp(o, "t"))
      mode = 't';
    else if (!strcmp(o, "e")) {
      if (argc - i - 1 != PG26_VARS)
        usage();
      return eval(argv + i + 1);
    } else if (i + 1 < argc && !strcmp(o, "b"))
      bits = number(argv[++i]);
    else if (i + 1 < argc && !strcmp(o, "w"))
      mode = 'w', showN = number(argv[++i]);
    else if (i + 1 < argc && !strcmp(o, "r"))
      mode = 'r', count = number(argv[++i]);
    else if (i + 1 < argc && !strcmp(o, "x"))
      max = number(argv[++i]);
    else
      usage();
  }
  if (bits < 64)
    bits = 1ul << bits;     /* -b 26 means 2^26 bits */
  if (mode == 't')
    return pg26_selftest(1) != 0;
  if (mode == 'w')
    return show(showN, bits);
  if (mode == 'r')
    return randomly(count, max);
  if (i + 1 < argc)
    from = number(argv[i++]);
  if (i < argc)
    to = number(argv[i++]);
  if (i < argc)
    usage();
  return list(from, to, bits, verbose);
}
