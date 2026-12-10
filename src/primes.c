/* primes.c - list every prime from 3 (the first odd prime) up to a limit.
 *
 *   ./primes [-c] [limit]
 *
 * limit is one of these three, written any of these ways:
 *
 *   26  or 2^26  or 67108864      2^26
 *   4205260800                    4205260800
 *   32  or 2^32  or 4294967296    2^32
 *
 * Any other decimal number from 3 to 2^32 also works. The default is 2^26.
 * The limit is inclusive. Primes are written in increasing order, one per
 * line in decimal, on stdout. -c prints only how many there are.
 *
 * It is a segmented sieve of Eratosthenes over the odd numbers only: the
 * odd primes below 2^16 = sqrt(2^32) cross off their odd multiples in one
 * cache-sized window at a time, so memory stays small (well under 1 MB)
 * even at 2^32.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXLIMIT 4294967296ULL      /* 2^32 */
#define ROOT     65536U             /* sqrt(2^32) */
#define SEGMENT  (1U << 18)         /* odd numbers per window */

static uint32_t base[ROOT / 2];     /* odd primes below 2^16 */
static uint64_t next[ROOT / 2];     /* next odd multiple to cross off */
static size_t nbase;

static unsigned char seg[SEGMENT];  /* seg[i] stands for lo + 2i */

static char out[1 << 20];
static size_t outlen;

static void flush(void)
{
  if (outlen && fwrite(out, 1, outlen, stdout) != outlen) {
    perror("primes: write");
    exit(1);
  }
  outlen = 0;
}

static void emit(uint64_t n)
{
  char tmp[24];
  int len = 0;

  if (outlen > sizeof out - sizeof tmp)
    flush();
  do {
    tmp[len++] = (char)('0' + n % 10);
    n /= 10;
  } while (n);
  while (len)
    out[outlen++] = tmp[--len];
  out[outlen++] = '\n';
}

/* the odd primes p with p*p <= limit, by a small plain sieve */
static void sieve_base(uint64_t limit)
{
  static unsigned char comp[ROOT];
  uint32_t p, m;

  for (p = 3; p < ROOT; p += 2) {
    if (comp[p])
      continue;
    if ((uint64_t)p * p > limit)
      break;
    base[nbase] = p;
    next[nbase] = (uint64_t)p * p;
    nbase++;
    for (m = p * p; m < ROOT; m += 2 * p)
      comp[m] = 1;
  }
}

static int parse_limit(const char *s, uint64_t *limit)
{
  char *end;
  unsigned long long v;

  if (!strncmp(s, "2^", 2))
    s += 2;
  else if (strcmp(s, "26") && strcmp(s, "32"))
    goto number;
  /* an exponent: 26 or 32, or 2^N for N up to 32 */
  v = strtoull(s, &end, 10);
  if (*s < '0' || *s > '9' || *end || v < 2 || v > 32)
    return -1;
  *limit = 1ULL << v;
  return 0;

number:
  if (*s < '0' || *s > '9')
    return -1;
  v = strtoull(s, &end, 10);
  if (*end || v < 3 || v > MAXLIMIT)
    return -1;
  *limit = v;
  return 0;
}

static void usage(void)
{
  fprintf(stderr,
          "usage: primes [-c] [limit]\n"
          "  limit: 26 or 2^26 (default), 4205260800, 32 or 2^32,\n"
          "         or any number from 3 to 4294967296\n"
          "  -c     print only the count\n");
  exit(2);
}

int main(int argc, char **argv)
{
  uint64_t limit = 1ULL << 26, lo, hi, count = 0;
  int countonly = 0, i;
  size_t k;

  for (i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-c"))
      countonly = 1;
    else if (!strcmp(argv[i], "-h") || parse_limit(argv[i], &limit))
      usage();
  }

  sieve_base(limit);

  /* windows of odd numbers lo, lo+2, ..., hi - 2 */
  for (lo = 3; lo <= limit; lo = hi) {
    uint64_t n = SEGMENT;
    uint64_t j;

    hi = lo + 2 * n;
    if (hi > limit + 1) {
      n = (limit - lo) / 2 + 1;
      hi = lo + 2 * n;
    }
    memset(seg, 0, n);

    for (k = 0; k < nbase; k++) {
      uint64_t step = base[k], m = next[k];
      if (m >= hi)
        continue;
      for (j = (m - lo) / 2; j < n; j += step)
        seg[j] = 1;
      next[k] = lo + 2 * j;
    }

    for (j = 0; j < n; j++) {
      if (seg[j])
        continue;
      count++;
      if (!countonly)
        emit(lo + 2 * j);
    }
  }

  if (countonly)
    printf("%llu\n", (unsigned long long)count);
  flush();
  return fflush(stdout) ? 1 : 0;
}
