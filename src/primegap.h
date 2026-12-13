/* primegap.h - the first prime gap of a given size.
 *
 * A prime gap of size N is N composites in a row with a prime on each
 * side, so the two primes differ by N + 1: 23 and 29 have the gap of size
 * 5 (24 25 26 27 28) between them. Primes are counted from 2, the 1st.
 */
#ifndef PRIMEGAP_H
#define PRIMEGAP_H

#include <stdint.h>

#define PRIMEGAP_MAXLIMIT (1U << 26)

struct primegap {
  uint32_t size;     /* composites in between */
  uint32_t p, q;     /* the primes on each side */
  uint32_t index;    /* p is prime number index, q is index + 1 */
};

/* comp[n] for 0 <= n <= limit: 1 if n is 0, 1 or composite, 0 if prime.
 * Returns NULL if out of memory. Free it with free(). */
unsigned char *primegap_sieve(uint32_t limit);

/* Find the first gap of exactly size composites. Returns 0 and fills *g,
 * or -1 if there is none with q at most PRIMEGAP_MAXLIMIT (sizes other
 * than 0 are always odd, as every prime after 2 is odd). */
int primegap_first(uint32_t size, struct primegap *g);

#endif
