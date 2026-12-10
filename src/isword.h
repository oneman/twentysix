/* isword.h - is this the start of a proper word?
 *
 * A proper word is a sequence of 2 to 25 letters terminated by any
 * nonletter. A letter is what isalpha() says in the C locale: a-z, and
 * the same 26 letters in upper case A-Z.
 */
#ifndef ISWORD_H
#define ISWORD_H

#include <stddef.h>

#define WORD_MIN 2
#define WORD_MAX 25

/* Look at the letters at the start of str, ending at the first nonletter
 * or after len bytes, whichever comes first. Returns
 *
 *   0       not a word: no letter at str, or 26 or more letters (an
 *           abominable letteration)
 *   1       a single letter
 *   2..25   a proper word, of that many letters
 */
int isword(char *str, size_t len);

#endif
