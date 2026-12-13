/* fact47.c - fact 47 of doc/facts.txt, as text.
 *
 *   26 = 2 x 13 is written with the digits 1, 2 and 3, each once. 26 and
 *   62 = 2 x 31 are the only numbers whose prime factors, written out,
 *   use 1, 2 and 3 once each.
 *
 * A product that uses exactly those three digits can only be made of
 * primes whose digits come from 1, 2 and 3 with none repeated: 2, 3, 13,
 * 23 and 31 (1 is not prime, and 12, 21, 32 and the six three-digit
 * ones are not either: 123, 132, 213, 231, 312 and 321 all have digit
 * sum 6, so 3 divides them). Their products that use each digit once
 * are 2 x 13 = 26 and 2 x 31 = 62; 3 with 12 or 21 is out.
 *
 *   ./fact47        show it: the primes made of 1, 2 and 3, the ways to
 *                   multiply them, and a search up to 10^6
 *   ./fact47 N      the prime factors of N written out, and their
 *                   digits (2 to 10^12)
 *   ./fact47 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

/* N's prime factors written out with x between them, smallest first */
static void factors(u64 n, char *out, size_t len)
{
  u64 p;
  size_t k = 0;
  out[0] = 0;
  for (p = 2; p * p <= n; p += p == 2 ? 1 : 2)
    while (n % p == 0) {
      k += snprintf(out + k, len - k, "%s%llu", k ? " x " : "", p);
      n /= p;
    }
  if (n > 1) snprintf(out + k, len - k, "%s%llu", k ? " x " : "", n);
}

/* how often each digit 0 to 9 appears in s */
static void digits(const char *s, int *d)
{
  memset(d, 0, 10 * sizeof *d);
  for (; *s; s++) if (*s >= '0' && *s <= '9') d[*s - '0']++;
}

static int one23(const int *d)
{
  int i;
  for (i = 0; i < 10; i++) if (d[i] != (i >= 1 && i <= 3)) return 0;
  return 1;
}

static int isprime(u64 n)
{
  u64 p;
  if (n < 2) return 0;
  for (p = 2; p * p <= n; p++) if (n % p == 0) return 0;
  return 1;
}

static int search(u64 lim, u64 *hit, int max)
{
  u64 n;
  int k = 0, d[10];
  char buf[256];
  for (n = 2; n <= lim; n++) {
    factors(n, buf, sizeof buf);
    digits(buf, d);
    if (one23(d) && k < max) hit[k++] = n;
  }
  return k;
}

static int check(void)
{
  u64 hit[8];
  int k = search(100000, hit, 8);
  return !(k == 2 && hit[0] == 26 && hit[1] == 62 && 2 * 13 == 26 && 2 * 31 == 62 &&
           isprime(13) && isprime(31) && !isprime(12) && !isprime(21) && !isprime(32) &&
           !isprime(123) && !isprime(321));
}

int main(int argc, char **argv)
{
  static const char *cand[] = { "1", "2", "3", "12", "13", "21", "23", "31", "32",
                                "123", "132", "213", "231", "312", "321" };
  char buf[256];
  int d[10], i, k;
  u64 hit[16];

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    u64 n = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || n < 2 || n > 1000000000000ULL) {
      fprintf(stderr, "usage: fact47 [-c] [N]   (N from 2 to 10^12)\n");
      return 2;
    }
    factors(n, buf, sizeof buf);
    digits(buf, d);
    printf("%llu = %s\n\ndigits used:", n, buf);
    for (i = 0; i < 10; i++) if (d[i]) printf("  %d x%d", i, d[i]);
    printf("\n%s\n", one23(d) ? "that is 1, 2 and 3, once each" : "not 1, 2 and 3 once each");
    return 0;
  }
  printf("fact 47: 26 = 2 x 13 uses the digits 1, 2 and 3 once each, and only 26 and\n"
         "62 = 2 x 31 have prime factors that do\n\n");
  printf("numbers made of 1, 2 and 3 with no digit twice, and whether they are prime:\n\n");
  for (i = 0; i < (int)(sizeof cand / sizeof *cand); i++) {
    u64 v = strtoull(cand[i], NULL, 10);
    printf("  %4s  %s\n", cand[i], isprime(v) ? "prime" : v == 1 ? "not prime (1)" :
           v % 3 == 0 ? "3 divides it" : "not prime");
  }
  printf("\nso the factors can only be 2, 3, 13, 23 and 31, and the products that\n"
         "use each digit once are\n\n  2 x 13 = 26\n  2 x 31 = 62\n\n");
  k = search(1000000, hit, 16);
  printf("every n from 2 to 10^6 whose prime factors use 1, 2 and 3 once each:");
  for (i = 0; i < k; i++) printf(" %llu", hit[i]);
  printf("\n");
  return 0;
}
