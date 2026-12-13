/* fact29.c - fact 29 of doc/facts.txt, as text.
 *
 *   Spreadsheet column labels A, B, ..., Z, AA, AB, ... are bijective
 *   base-26 numerals.
 *
 * The digits are A = 1 to Z = 26, with no zero, and the places are worth
 * 1, 26, 26^2 = 676, 26^3 = 17,576, ...: so Z = 26, AA = 26 + 1 = 27,
 * ZZ = 26 x 26 + 26 = 702 and AAA = 676 + 26 + 1 = 703. Every whole
 * number from 1 up has exactly one label. There are 26 one-letter
 * labels, 676 of two letters and 17,576 of three, and one letter
 * carries log2 26 = 4.70 bits.
 *
 *   ./fact29        show it: the first labels, the place values, and
 *                   the counts
 *   ./fact29 N      the label of column N (1 to 10^18), digit by digit
 *   ./fact29 LABEL  the column number of LABEL (A to 13 letters)
 *   ./fact29 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;
#define MAXNUM 1000000000000000000ull
#define MAXLEN 13

/* the label of n >= 1: take off one before each division, as no digit is 0 */
static char *label(u64 n, char *s)
{
  char t[32];
  int k = 0, i;
  while (n) { n--; t[k++] = 'A' + n % 26; n /= 26; }
  for (i = 0; i < k; i++) s[i] = t[k - 1 - i];
  s[k] = 0;
  return s;
}

static u64 number(const char *s)
{
  u64 n = 0;
  for (; *s; s++) n = n * 26 + (u64)(toupper((unsigned char)*s) - 'A' + 1);
  return n;
}

static int check(void)
{
  char s[32], odo[32] = "A";
  u64 n;
  int len = 1, i;
  for (n = 1; n <= 1000000; n++) {
    if (number(label(n, s)) != n) return 1;
    /* count up a second way, like an odometer whose wheels run A..Z */
    if (strcmp(s, odo)) return 1;
    for (i = len - 1; i >= 0 && odo[i] == 'Z'; i--) odo[i] = 'A';
    if (i >= 0) odo[i]++;
    else { memmove(odo + 1, odo, len + 1); odo[0] = 'A'; len++; }
  }
  return !(number("Z") == 26 && number("AA") == 27 && number("ZZ") == 702 &&
           number("AAA") == 703 && !strcmp(label(26, s), "Z") && !strcmp(label(702, s), "ZZ") &&
           !strcmp(label(703, s), "AAA") && 26 * 26 == 676 && 26 * 26 * 26 == 17576 &&
           fabs(log2(26) - 4.70) < 0.005);
}

/* n and its label, digit by digit */
static void explain(u64 n)
{
  char s[32];
  u64 place[MAXLEN + 1], sum = 0;
  int len, i, row;
  label(n, s);
  len = strlen(s);
  place[len - 1] = 1;
  for (i = len - 2; i >= 0; i--) place[i] = place[i + 1] * 26;
  printf("column %llu is %s:\n", n, s);
  for (row = 0; row < len; row += 3) {   /* three places to a block */
    int end = row + 3 < len ? row + 3 : len;
    printf("\n  ");
    for (i = row; i < end; i++) printf("%s%c x %llu", i > row ? " + " : row ? "+ " : "", s[i], place[i]);
    printf("\n  ");
    for (i = row; i < end; i++) {
      printf("%s%d x %llu", i > row ? " + " : row ? "+ " : "", s[i] - 'A' + 1, place[i]);
      sum += (u64)(s[i] - 'A' + 1) * place[i];
    }
    printf("\n");
  }
  printf("\n  = %llu\n", sum);
  if (len > 1) {
    u64 before = 0;
    for (i = 0; i < len - 1; i++) before += place[i] ;
    printf("\n%llu labels have fewer than %d letters (26 + 26^2 + ...), so the first of\n"
           "%d letters is %.*s = %llu\n", before, len, len, len, "AAAAAAAAAAAAA", before + 1);
  }
}

int main(int argc, char **argv)
{
  char s[32];
  u64 n;
  int i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    const char *a = argv[1];
    int digits = 1, letters = 1;
    for (i = 0; a[i]; i++) {
      digits = digits && isdigit((unsigned char)a[i]);
      letters = letters && isalpha((unsigned char)a[i]) && (a[i] | 32) >= 'a' && (a[i] | 32) <= 'z';
    }
    n = digits && *a ? strtoull(a, 0, 10) : 0;
    if (!*a || (digits && (n < 1 || n > MAXNUM || strlen(a) > 19)) ||
        (letters && strlen(a) > MAXLEN) || (!digits && !letters)) {
      fprintf(stderr, "usage: fact29 [-c] [N | LABEL]   (N from 1 to 10^18, LABEL of 1 to %d "
              "letters)\n", MAXLEN);
      return 2;
    }
    if (letters) {
      for (i = 0; a[i]; i++) s[i] = toupper((unsigned char)a[i]);
      s[i] = 0;
      explain(number(s));
    } else {
      explain(n);
    }
    return 0;
  }

  printf("fact 29: spreadsheet column labels A, B, ..., Z, AA, AB, ... are bijective\n"
         "base-26 numerals\n\n");
  printf("the digits are A = 1 to Z = 26, with no zero, and the places are worth\n"
         "1, 26, 26^2, 26^3, ...\n\n");
  for (n = 1; n <= 30; n++) printf(n % 6 ? "%4llu %-4s" : "%4llu %s\n", n, label(n, s));
  printf("   ...\n");
  {
    static const u64 show[] = { 52, 53, 676, 677, 702, 703, 704, 18278, 18279 };
    for (i = 0; i < 9; i++)
      printf(i % 5 == 4 || i == 8 ? "%6llu %s\n" : "%6llu %-4s", show[i], label(show[i], s));
  }
  printf("\n");
  printf("  Z   = 26                    the last one-letter label\n");
  printf("  AA  = 1 x 26 + 1  = %llu        the first of two letters\n", number("AA"));
  printf("  ZZ  = 26 x 26 + 26 = %llu      the last of two\n", number("ZZ"));
  printf("  AAA = 676 + 26 + 1 = %llu      the first of three\n\n", number("AAA"));
  printf("letters  labels         place value of the first letter\n");
  for (i = 1, n = 26; i <= 4; i++, n *= 26)
    printf("%7d  26^%d = %-8llu %llu\n", i, i, n, n / 26);
  printf("\none letter carries log2 26 = %.2f bits, between 4 (16 letters) and 5 (32)\n",
         log2(26));
  printf("\n./fact29 N gives the label of N, ./fact29 LABEL its number\n");
  return 0;
}
