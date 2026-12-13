/* primegap.c - the first prime gap of a given size, by sieving. */
#include <stdlib.h>
#include <string.h>

#include "primegap.h"

unsigned char *primegap_sieve(uint32_t limit)
{
  unsigned char *comp = malloc((size_t)limit + 1);
  uint64_t i, j;

  if (!comp) return NULL;
  memset(comp, 0, (size_t)limit + 1);
  comp[0] = 1;
  if (limit >= 1) comp[1] = 1;
  for (i = 2; i * i <= limit; i++)
    if (!comp[i])
      for (j = i * i; j <= limit; j += i) comp[j] = 1;
  return comp;
}

int primegap_first(uint32_t size, struct primegap *g)
{
  uint32_t limit = 64;

  if (size && !(size & 1)) return -1;
  for (;;) {
    unsigned char *comp = primegap_sieve(limit);
    uint32_t n, last = 0, index = 0;

    if (!comp) return -1;
    for (n = 2; n <= limit; n++) {
      if (comp[n]) continue;
      if (last && n - last - 1 == size) {
        g->size = size; g->p = last; g->q = n; g->index = index;
        free(comp);
        return 0;
      }
      last = n;
      index++;
    }
    free(comp);
    if (limit >= PRIMEGAP_MAXLIMIT) return -1;
    limit *= 2;
  }
}
