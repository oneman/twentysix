/* primegen26.h - the 26 variable prime generating polynomial of Jones,
 * Sato, Wada and Wiens (1976), and an explicit point at which it takes
 * any given prime as its value.
 *
 * With k, the 26 variables a..z ranging over the nonnegative integers,
 *
 *   P = (k+2) (1 - B1^2 - B2^2 - ... - B14^2)
 *
 * where B1..B14 are the 14 brackets of pg26_brackets(). Its positive
 * values are exactly the primes: when all 14 brackets are 0 the value is
 * the prime k+2, and otherwise P <= 0.
 */
#ifndef PRIMEGEN26_H
#define PRIMEGEN26_H

#include <stdint.h>
#include <gmp.h>

#define PG26_VARS 26     /* a..z, index 0..25, k is index 10 */
#define PG26_EQS  14     /* brackets B1..B14 */
#define PG26_MODS 4      /* check primes used for the modular evaluation */

/* The size of a number too big to hold: it is exp2(exp2(...(x))), with
 * exp2 applied h times. h = 0 is the number itself (x < 2^1000), h = 1
 * means 2^x, h = 2 means 2^2^x, and so on; whenever h > 0, x >= 1000. */
typedef struct {
  int h;
  double x;
} pg26_size;

/* how a variable or a bracket is known */
enum { PG26_NONE, PG26_MOD, PG26_EXACT };

typedef struct {
  unsigned long k;            /* polynomial k; the candidate is k + 2 */
  int prime;                  /* Wilson: (k+1)! + 1 divisible by k + 2 */
  int built;                  /* 0 if the witness was too big to build */
  unsigned long limit;        /* largest exact value, in bits */

  int known[PG26_VARS];       /* PG26_EXACT: v[] holds the value;
                                 PG26_MOD: only residues are known */
  mpz_t v[PG26_VARS];
  pg26_size size[PG26_VARS];  /* every variable's size */

  int nmod;                   /* check primes that worked */
  uint64_t mod[PG26_MODS];
  uint64_t res[PG26_MODS][PG26_VARS];

  int eq[PG26_EQS];           /* PG26_EXACT: bracket computed exactly;
                                 PG26_MOD: only modulo the check primes */
  int eqzero[PG26_EQS];       /* 1 if the bracket is 0 (or 0 mod all) */
  mpz_t br[PG26_EQS];         /* exact brackets */

  int exactvalue;             /* value is exact: all brackets are exact
                                 or (by the theorem) known to be 0 */
  mpz_t value;                /* P at the witness */
  uint64_t valmod[PG26_MODS]; /* P mod each check prime */
} pg26_t;

void pg26_init(pg26_t *w);
void pg26_clear(pg26_t *w);

/* Build the witness for k + 2 (k >= 0) from the proof of Theorem 2.12
 * and evaluate the polynomial there. Values up to limit bits are
 * computed exactly; every variable is also computed modulo a few random
 * 62 bit primes. Returns 1 if the value is the prime k + 2, 0 if it is
 * not positive (k + 2 composite: then only bracket B2, Wilson's theorem,
 * fails and the value is exactly (k+2)(1 - B2^2)), -1 if z alone would
 * need more than limit bits, or -2 if one of the checks along the way
 * failed (a bug). The value is stored in prime. */
int primegen26(mpz_t prime, unsigned long k, unsigned long limit,
               pg26_t *w);

/* The 14 brackets at v[0..25] (v[10] is k), exactly, or modulo mod if
 * mod is not NULL. */
void pg26_brackets(mpz_t br[PG26_EQS], mpz_t *const v, const mpz_t mod);

/* P at v[0..25], exactly or modulo mod. */
void pg26_eval(mpz_t value, mpz_t *const v, const mpz_t mod);

/* Which variables each bracket uses, as a bit mask (bit 0 = a). */
extern const uint32_t pg26_uses[PG26_EQS];

/* Text for a size: "1234", "2^1.2e+05", "2^2^3891.6", ... */
void pg26_size_str(char *buf, size_t len, pg26_size s);

/* A number in decimal, cut to its ends when longer than width digits;
 * past 30000 bits only its leading digits and its length. */
void pg26_mpz_str(char *buf, size_t len, const mpz_t z, int width);

/* The super-logarithm of a size: how many times log2 brings it down to
 * 1 or less, plus what is left (so 2^2^2^x is 3 + slog2(x)). A single
 * slowly growing number for drawing. */
double pg26_size_height(pg26_size s);

/* Self test against Zheng's explicit solution for the prime 2 and the
 * modular machinery. Returns the number of failures; prints to stdout
 * when verbose. */
int pg26_selftest(int verbose);

#endif
