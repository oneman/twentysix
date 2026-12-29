/* pi.h - the digits of pi, for facts 56 to 58 and 61, and
 * some searches in them.
 *
 * pi_digits(d, n) writes the first n digits of pi into d as the numbers
 * 0 to 9, the leading 3 first: d[0] = 3, d[1] = 1, d[2] = 4, ... so d[k]
 * is the kth digit after the decimal point. It is the spigot of
 * Rabinowitz and Wagon ("A spigot algorithm for the digits of pi",
 * American Mathematical Monthly 102, 1995), with 10 digits more worked out
 * than asked for so the last ones are settled. Time grows as n^2: 10^4
 * digits take about a second. Returns 0, or -1 if out of memory.
 */
#ifndef PI_H
#define PI_H

#include <stdlib.h>

static int pi_digits(unsigned char *d, long n)
{
  long m = n + 10, len = m * 10 / 3 + 1, i, j, k = -1, nines = 0;
  unsigned long *a = malloc(len * sizeof *a), x, q;
  int pre = 0;

  if (!a) return -1;
  for (i = 0; i < len; i++) a[i] = 2;
  /* each pass gives one digit, held back as pre while 9s may follow it,
   * since a carry can still turn 4 9 9 into 5 0 0 */
#define PUT(v) do { if (k >= 0 && k < n) d[k] = (unsigned char)(v); k++; } while (0)
  for (j = 0; j < m; j++) {
    for (q = 0, i = len; i > 0; i--) {
      x = 10 * a[i - 1] + q * (unsigned long)i;
      a[i - 1] = x % (2 * i - 1);
      q = x / (2 * i - 1);
    }
    a[0] = q % 10;
    q /= 10;
    if (q == 9) nines++;
    else if (q == 10) {
      PUT(pre + 1);
      for (; nines; nines--) PUT(0);
      pre = 0;
    } else {
      PUT(pre);           /* the first one is a 0 before the 3, dropped */
      pre = (int)q;
      for (; nines; nines--) PUT(9);
    }
  }
#undef PUT
  free(a);
  return 0;
}

/* The searches below take p[1] to p[n], the digits by position: position
 * 1 is the 3, position 2 the first digit after the point (so a digit's
 * position is one more than its decimal place). */

/* the first string of len digits to come round a second time: the one
 * whose second copy ends soonest. Sets *a and *b to where its first and
 * second copies start and returns 1, or returns 0 if none by position n. */
static inline int pi_firstrep(const unsigned char *p, int n, int len, int *a, int *b)
{
  int i, j, k;
  for (j = 2; j + len - 1 <= n; j++)
    for (i = 1; i < j; i++) {
      for (k = 0; k < len && p[i + k] == p[j + k]; k++) ;
      if (k == len) { *a = i; *b = j; return 1; }
    }
  return 0;
}

/* where the first run of len equal digits starts, or 0 if none by n */
static inline int pi_firstrun(const unsigned char *p, int n, int len)
{
  int i, k;
  for (i = 1; i + len - 1 <= n; i++) {
    for (k = 1; k < len && p[i + k] == p[i]; k++) ;
    if (k == len) return i;
  }
  return 0;
}

/* for the strings of len digits, with values v from 0 to 10^len - 1:
 * first[v] and second[v] = where the first and second copies start, 0 if
 * not by n. Returns how many came twice. len is 1 to 4. */
static inline int pi_twice(const unsigned char *p, int n, int len, int *first, int *second)
{
  int i, k, v, m = 1, seen = 0;
  for (k = 0; k < len; k++) m *= 10;
  for (v = 0; v < m; v++) first[v] = second[v] = 0;
  for (i = 1; i + len - 1 <= n; i++) {
    for (v = 0, k = 0; k < len; k++) v = v * 10 + p[i + k];
    if (!first[v]) first[v] = i;
    else if (!second[v]) { second[v] = i; seen++; }
  }
  return seen;
}

/* first[v] = where the string of len digits with value v (0 to 10^len - 1)
 * first starts, 0 if not by n. Returns how many of the 10^len were seen;
 * *last is the value seen last. len is 1 to 4. */
static inline int pi_firsts(const unsigned char *p, int n, int len, int *first, int *last)
{
  int i, k, v, m = 1, seen = 0;
  for (k = 0; k < len; k++) m *= 10;
  for (v = 0; v < m; v++) first[v] = 0;
  *last = -1;
  for (i = 1; i + len - 1 <= n; i++) {
    for (v = 0, k = 0; k < len; k++) v = v * 10 + p[i + k];
    if (!first[v]) { first[v] = i; seen++; *last = v; }
  }
  return seen;
}

#endif
