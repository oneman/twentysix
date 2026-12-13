/* fact11.c - fact 11 of doc/facts.txt, as text.
 *
 *   26! = 403,291,461,126,605,635,584,000,000 has 27 digits: the number
 *   of orderings of the 26 letters. And 2^26 = 67,108,864 bytes is 64 MiB.
 *
 * The first letter of an ordering can be any of 26, the next any of the
 * 25 left, and so on, so there are 26 x 25 x ... x 1 = 26! of them. The
 * product ends in 6 zeros, one for each factor 5 (5 10 15 20 25 25),
 * each paired with one of the many factors 2.
 *
 *   ./fact11        show it: n! for n up to 26, worked out exactly with
 *                   a small bignum, its digits and trailing zeros, and
 *                   2^26 in bytes
 *   ./fact11 N      the same for N! and 2^N (N from 1 to 1000)
 *   ./fact11 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 1000
#define LIMBS 300                  /* 1000! has 2568 digits */
#define BASE 1000000000u

struct big { int n; uint32_t d[LIMBS]; };   /* base 10^9, lowest limb first */

static void set(struct big *a, uint32_t v) { a->n = 1; a->d[0] = v; }

static void mul(struct big *a, uint32_t m)
{
  uint64_t carry = 0;
  int i;
  for (i = 0; i < a->n; i++) {
    uint64_t t = (uint64_t)a->d[i] * m + carry;
    a->d[i] = t % BASE;
    carry = t / BASE;
  }
  while (carry && a->n < LIMBS) { a->d[a->n++] = carry % BASE; carry /= BASE; }
}

/* a /= m, returns the remainder */
static uint32_t divide(struct big *a, uint32_t m)
{
  uint64_t r = 0;
  int i;
  for (i = a->n - 1; i >= 0; i--) {
    uint64_t t = r * BASE + a->d[i];
    a->d[i] = t / m;
    r = t % m;
  }
  while (a->n > 1 && !a->d[a->n - 1]) a->n--;
  return r;
}

static char *str(const struct big *a, char *s)
{
  int i, k = sprintf(s, "%u", a->d[a->n - 1]);
  for (i = a->n - 2; i >= 0; i--) k += sprintf(s + k, "%09u", a->d[i]);
  return s;
}

/* s with a comma between groups of three digits */
static char *commas(const char *s, char *out)
{
  int n = strlen(s), i, k = 0;
  for (i = 0; i < n; i++) {
    if (i && (n - i) % 3 == 0) out[k++] = ',';
    out[k++] = s[i];
  }
  out[k] = 0;
  return out;
}

static void fact(struct big *a, unsigned n)
{
  set(a, 1);
  while (n > 1) mul(a, n--);
}

static int zeros(const char *s)
{
  int n = strlen(s), z = 0;
  while (z < n - 1 && s[n - 1 - z] == '0') z++;
  return z;
}

static int check(void)
{
  static struct big a, p;
  static char s[3000];
  double lg = 0;
  unsigned i;
  int ok;

  fact(&a, 26);
  ok = !strcmp(str(&a, s), "403291461126605635584000000");
  ok = ok && strlen(s) == 27 && zeros(s) == 26 / 5 + 26 / 25 && zeros(s) == 6;
  for (i = 2; i <= 26; i++) lg += log10(i);           /* digits another way */
  ok = ok && (int)floor(lg) + 1 == 27;
  for (i = 26; i >= 1; i--) ok = ok && divide(&a, i) == 0;   /* and back to 1 */
  ok = ok && a.n == 1 && a.d[0] == 1;
  set(&p, 1);
  for (i = 0; i < 26; i++) mul(&p, 2);
  ok = ok && !strcmp(str(&p, s), "67108864") && (1ul << 26) == 67108864ul &&
       64ul * 1024 * 1024 == 67108864ul;
  return !ok;
}

int main(int argc, char **argv)
{
  static struct big a, p;
  static char s[3000], c[4000];
  static const char *unit[] = { "bytes", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB", "ZiB", "YiB" };
  unsigned n = 26, k, f5 = 0, q;
  int len;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long v = strtoul(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > MAXN) {
      fprintf(stderr, "usage: fact11 [-c] [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = v;
  }

  if (n == 26)
    printf("fact 11: 26! = 403,291,461,126,605,635,584,000,000 has 27 digits: the number\n"
           "of orderings of the 26 letters. And 2^26 = 67,108,864 bytes is 64 MiB.\n\n");
  if (n >= 4)
    printf("%u! = %u x %u x ... x 1 orderings of %u things: the first can be any of %u,\n"
           "the next any of the %u left, and so on\n\n", n, n, n - 1, n, n, n - 1);
  else
    printf("%u! = %s orderings of %u thing%s\n\n", n,
           n == 1 ? "1" : n == 2 ? "2 x 1" : "3 x 2 x 1", n, n > 1 ? "s" : "");
  printf("   n  digits  n!\n");
  set(&a, 1);
  for (k = 1; k <= n; k++) {
    mul(&a, k);
    if (n > 30 && k > 10 && k + 10 <= n) {
      if (k == 11) printf("  ...\n");
      continue;
    }
    str(&a, s);
    len = strlen(s);
    if (len <= 60) printf("%4u  %6d  %s%s\n", k, len, commas(s, c), k == n ? "   <-" : "");
    else printf("%4u  %6d  %.20s ... %s%s\n", k, len, s, s + len - 20, k == n ? "   <-" : "");
  }
  str(&a, s);
  len = strlen(s);
  printf("\n%u! has %d digits", n, len);
  if (len <= 60) printf(":\n\n  %s\n", commas(s, c));
  else printf("\n");
  for (q = 5; q <= n; q *= 5) f5 += n / q;
  if (!f5)
    printf("\nit ends in no zero: none of 1..%u has a factor 5\n", n);
  else {
    printf("\nit ends in %d zero%s: the factors 5 in 1..%u number", zeros(s), f5 > 1 ? "s" : "", n);
    for (q = 5, k = 0; q <= n; q *= 5, k++) printf("%s %u/%u", k ? " +" : "", n, q);
    printf(" = %u,\nand each pairs with a factor 2 to make a 10\n", f5);
  }

  set(&p, 1);
  for (k = 0; k < n; k++) mul(&p, 2);
  str(&p, s);
  printf("\n2^%u = %s", n, strlen(s) <= 60 ? commas(s, c) : s);
  if (n >= 10 && n / 10 < sizeof unit / sizeof *unit) {
    if (n % 10 == 0) printf(" bytes is 1 %s", unit[n / 10]);
    else printf(" bytes is %u %s", 1u << (n % 10), unit[n / 10]);
    printf(":\n2^%u = 2^%u x 2^%u = %u x 1024^%u bytes", n, n % 10, n / 10 * 10, 1u << (n % 10),
           n / 10);
  }
  printf("\n");
  return 0;
}
