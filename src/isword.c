/* isword.c - see isword.h */
#include <ctype.h>

#include "isword.h"

int isword(char *str, size_t len)
{
  size_t n = 0;

  if (str == NULL)
    return 0;
  /* stop counting at 26: that is already too many */
  while (n < len && n <= WORD_MAX && isalpha((unsigned char)str[n]))
    n++;
  if (n > WORD_MAX)
    return 0;
  return (int)n;
}
