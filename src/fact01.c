/* fact01.c - fact 1 of doc/facts.txt, as text.
 *
 *   26 is in the middle of the first prime gap of size 5 between
 *   primes 9 and 10.
 *
 *   ./fact01        show it: the primes up to the 10th, the composites
 *                   after each one, and the five between 23 and 29
 *   ./fact01 N      the same for the first prime gap of size N
 *   ./fact01 -c     check the fact, print nothing; exit 0 if it holds
 *
 * A gap of size N is N composites in a row between two primes (see
 * primegap.h). Sizes other than 0 are odd, so the gap has one middle.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "primegap.h"

#define SHOW 40    /* list every prime if there are at most this many, */
#define ENDS 12    /* or else this many at each end */

static void row(uint32_t index, uint32_t p, uint32_t q, const struct primegap *g)
{
  uint32_t n, size = q ? q - p - 1 : 0;
  int col = 0;

  printf("%5u %9u", index, p);
  if (q) {
    printf("  ");
    if (size <= 12)
      for (n = p + 1; n < q; n++) col += printf("%u ", n);
    else
      col += printf("%u .. %u ", p + 1, q - 1);
    printf("%*s %5u", col < 30 ? 30 - col : 0, "", size);
    if (p == g->p) printf("   first of size %u", g->size);
  }
  putchar('\n');
}

static int show(const struct primegap *g)
{
  unsigned char *comp = primegap_sieve(g->q);
  uint32_t n, index = 0, last = 0;

  if (!comp) { fputs("fact01: out of memory\n", stderr); return 1; }

  if (g->size == 5 && g->index == 9)
    printf("fact 1: 26 is in the middle of the first prime gap of size 5 "
           "between primes 9 and 10\n\n");
  else
    printf("the first prime gap of size %u is between primes %u and %u\n\n",
           g->size, g->index, g->index + 1);

  printf("prime     value  composites after it             size\n");
  for (n = 2; n <= g->q; n++) {
    if (comp[n]) continue;
    index++;
    if (last && (g->index + 1 <= SHOW || index - 1 <= ENDS ||
                 index - 1 + ENDS > g->index))
      row(index - 1, last, n, g);
    else if (last && index - 1 == ENDS + 1)
      printf("  ...\n");
    last = n;
  }
  row(index, last, 0, g);
  free(comp);

  printf("\nprime %u is %u, prime %u is %u\n", g->index, g->p, g->index + 1, g->q);
  if (g->size == 0) {
    printf("nothing is between them, so the gap has no middle\n");
    return 0;
  }
  if (g->size == 1)
    printf("between them is 1 composite, the first time there is just 1:\n\n  ");
  else
    printf("between them are %u composites in a row, the first time there are %u:\n\n  ",
           g->size, g->size);
  if (g->size <= 25) {
    int col = 2, mid = 0;
    for (n = g->p + 1; n < g->q; n++) {
      if (n == g->p + 1 + g->size / 2) mid = col;
      col += printf(n + 1 < g->q ? "%u " : "%u", n);
    }
    printf("\n%*s", mid, "");
    for (n = g->p + 1 + g->size / 2; n; n /= 10) putchar('^');
    putchar('\n');
  } else {
    printf("%u .. %u\n", g->p + 1, g->q - 1);
  }
  printf("\n%u is in the middle\n", g->p + 1 + g->size / 2);
  return 0;
}

static int check(void)
{
  struct primegap g;
  unsigned char *comp;
  uint32_t n, index = 0, p9 = 0, p10 = 0;
  int ok;

  if (primegap_first(5, &g)) return 1;
  /* count the primes again, independently of primegap_first */
  if (!(comp = primegap_sieve(30))) return 1;
  for (n = 2; n <= 30; n++)
    if (!comp[n]) {
      index++;
      if (index == 9) p9 = n;
      if (index == 10) p10 = n;
    }
  ok = p9 == 23 && p10 == 29 && g.p == p9 && g.q == p10 && g.index == 9;
  for (n = 24; n <= 28; n++) ok = ok && comp[n];
  ok = ok && g.p + 1 + g.size / 2 == 26;
  free(comp);
  return !ok;
}

int main(int argc, char **argv)
{
  struct primegap g;
  uint32_t size = 5;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long v = strtoul(argv[1], &end, 10);
    if (*end || end == argv[1] || v > 1000) {
      fprintf(stderr, "usage: fact01 [-c] [size]\n");
      return 2;
    }
    size = v;
  }
  if (primegap_first(size, &g)) {
    if (size & 1)
      fprintf(stderr, "fact01: no prime gap of size %u below 2^26\n", size);
    else
      fprintf(stderr, "fact01: no prime gap has size %u: every prime after 2 "
              "is odd, so the count of numbers between two of them is odd\n", size);
    return 1;
  }
  return show(&g);
}
