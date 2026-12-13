/* fact10.c - fact 10 of doc/facts.txt, as text.
 *
 *   26 in other bases: 11010 in binary, 222 in base 3 (= 3^3 - 1, the
 *   largest three digit number), 101 in base 5 (a palindrome), 22 in
 *   base 12, 11 in base 25, 1A in hexadecimal.
 *
 * Digits past 9 are the letters A to Z. A repdigit has every digit the
 * same; a number that is all (b - 1)s in base b is b^k - 1, the largest
 * with k digits.
 *
 *   ./fact10        show it: 26 in every base from 2 to 36, with the
 *                   palindromes and repdigits marked, and the digits
 *                   multiplied out for the bases in the fact
 *   ./fact10 N      the same for N (0 to 10^18)
 *   ./fact10 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

#define MAXN 1000000000000000000ULL

static const char DIG[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

/* n in base b into s; returns the number of digits */
static int tobase(u64 n, int b, char *s)
{
  char t[72];
  int k = 0, i;
  do { t[k++] = DIG[n % b]; n /= b; } while (n);
  for (i = 0; i < k; i++) s[i] = t[k - 1 - i];
  s[k] = 0;
  return k;
}

/* read the digits back, by Horner's rule */
static u64 frombase(const char *s, int b)
{
  u64 v = 0;
  for (; *s; s++) v = v * b + (u64)(strchr(DIG, *s) - DIG);
  return v;
}

static int ispal(const char *s)
{
  int i, j;
  for (i = 0, j = (int)strlen(s) - 1; i < j; i++, j--) if (s[i] != s[j]) return 0;
  return 1;
}

static int isrep(const char *s) { const char *p = s; while (*p == *s) p++; return !*p; }

static int check(void)
{
  static const struct { int b; const char *s; } want[] = {
    { 2, "11010" }, { 3, "222" }, { 5, "101" }, { 12, "22" }, { 25, "11" }, { 16, "1A" } };
  char s[72];
  int i, ok = 1;
  for (i = 0; i < 6; i++) {
    tobase(26, want[i].b, s);
    ok = ok && !strcmp(s, want[i].s) && frombase(want[i].s, want[i].b) == 26;
  }
  /* 222 in base 3 is 3^3 - 1, and 2 x 9 + 2 x 3 + 2 = 26 by hand */
  return !(ok && 3 * 3 * 3 - 1 == 26 && 2 * 9 + 2 * 3 + 2 == 26 && ispal("101") &&
           isrep("222") && isrep("22") && isrep("11"));
}

int main(int argc, char **argv)
{
  u64 n = 26;
  char s[72];
  int b, k, len;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    unsigned long long a = strtoull(argv[1], &end, 10);
    if (*end || end == argv[1] || argv[1][0] == '-' || a > MAXN) {
      fprintf(stderr, "usage: fact10 [-c] [N]   (N from 0 to 10^18)\n");
      return 2;
    }
    n = a;
  }
  if (n == 26)
    printf("fact 10: 26 in other bases: 11010 in binary, 222 in base 3, 101 in base 5, "
           "22 in base 12, 11 in base 25, 1A in hex\n\n");
  printf("%llu in every base from 2 to 36:\n\n", n);
  len = tobase(n, 2, s);
  for (b = 2; b <= 36; b++) {
    const char *note = "";
    k = tobase(n, b, s);
    if (k == 1) note = "one digit";
    else if (isrep(s) && s[0] == DIG[b - 1]) note = "repdigit, all b - 1: the largest with that many digits";
    else if (isrep(s)) note = "repdigit";
    else if (ispal(s)) note = "palindrome";
    printf("  base %2d  %*s%s%s\n", b, len, s, *note ? "  " : "", note);
  }

  printf("\nthe digits multiplied out:\n\n");
  for (b = 2; b <= 36; b++) {
    k = tobase(n, b, s);
    if (n == 26 ? !(b == 2 || b == 3 || b == 5 || b == 12 || b == 16 || b == 25)
                : (k == 1 || (!ispal(s) && b != 2 && b != 16)))
      continue;
    printf("  %s in base %d = ", s, b);
    for (len = 0; len < k; len++) {
      int e = k - 1 - len, d = (int)(strchr(DIG, s[len]) - DIG);
      if (k > 12) { printf("..."); break; }
      if (len) fputs(" + ", stdout);
      if (e == 0) printf("%d", d);
      else if (e == 1) printf("%d x %d", d, b);
      else printf("%d x %d^%d", d, b, e);
    }
    printf(" = %llu", frombase(s, b));
    if (isrep(s) && s[0] == DIG[b - 1] && k > 1) printf(" = %d^%d - 1", b, k);
    printf("\n");
  }
  return 0;
}
