/* fact49x.c - fact 49 of doc/facts.txt, in an X window.
 *
 *   There are 26 minimal primes in base 10: every prime has one of them
 *   among its digits, in order, and none of them has another.
 *
 *   ./fact49x       the 26 as tiles, and a prime written big with the
 *                   digits of the minimal prime inside it lit; it starts
 *                   at 60649 and steps through the primes made only of
 *                   the digits 0 1 4 6 8 9 (any 2 3 5 7 would be one)
 *   ./fact49x N     start at the first such prime from N (to 10^9)
 *
 * Left and right (or - and +) step to the prime before or after;
 * escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

static const char *mp[26] = { "2", "3", "5", "7", "11", "19", "41", "61", "89", "409", "449",
  "499", "881", "991", "6469", "6949", "9001", "9049", "9649", "9949", "60649", "666649",
  "946669", "60000049", "66000049", "66600049" };
static long p = 60649;

static int isprime(long n)
{
  long d;
  if (n < 2) return 0;
  if (n % 2 == 0) return n == 2;
  for (d = 3; d * d <= n; d += 2) if (n % d == 0) return 0;
  return 1;
}

static int okdigits(long n)
{
  for (; n; n /= 10) { int d = n % 10; if (d == 2 || d == 3 || d == 5 || d == 7) return 0; }
  return 1;
}

/* the next (dir 1) or previous (-1) prime of digits 0 1 4 6 8 9 */
static long step(long n, int dir)
{
  for (n += dir; n > 1 && n < 1000000000; n += dir) if (okdigits(n) && isprime(n)) return n;
  return 0;
}

/* where a's digits sit in b, as a mask; 0 if not there */
static unsigned where(const char *a, const char *b)
{
  unsigned m = 0;
  int i;
  for (i = 0; b[i] && *a; i++) if (*a == b[i]) { m |= 1u << i; a++; }
  return *a ? 0 : m;
}

static void draw(int w, int h)
{
  int top, i, x, y, cw, found = -1, len, t;
  unsigned mask = 0;
  char s[24], buf[200];

  snprintf(s, sizeof s, "%ld", p);
  for (i = 0; i < 26 && found < 0; i++) if ((mask = where(mp[i], s))) found = i;
  snprintf(buf, sizeof buf, "fact 49: 26 minimal primes: every prime holds one of them in "
           "its digits, and none holds another");
  top = fx_head(w, h, buf, "left/right: the prime of digits 0 1 4 6 8 9 before or after   "
                "escape or q: quit");

  /* the 26 tiles, in two rows of 13 */
  cw = (w - 2 * MARGIN) / 13;
  for (i = 0; i < 26; i++) {
    x = MARGIN + i % 13 * cw;
    y = top + i / 13 * (2 * FW_CHAR_H + 14);
    fw_fill(x + 2, y, cw - 4, 2 * FW_CHAR_H + 8, i == found ? HOT : i < 4 ? ONE : CELL);
    snprintf(buf, sizeof buf, "#%d", i + 1);
    fx_ctext(x, y + 3, cw, buf, i == found ? DARK : DIM);
    fx_ctext(x, y + FW_CHAR_H + 5, cw, mp[i], i == found ? DARK : i < 4 ? DIM : FG);
  }

  /* the prime, big, each digit in a tile */
  len = strlen(s);
  t = (w - 2 * MARGIN) / (len + 1);
  if (t > 100) t = 100;
  y = top + 2 * (2 * FW_CHAR_H + 14) + 3 * FW_CHAR_H;
  x = (w - len * t) / 2;
  for (i = 0; i < len; i++) {
    char c[2] = { s[i], 0 };
    int on = mask >> i & 1, sc = (t - 6) / 10;
    fw_fill(x + i * t + 3, y, t - 6, t - 6, on ? HOT : CELL);
    if (sc < 1) sc = 1;
    fx_big(x + i * t + 3 + (t - 6 - 7 * sc) / 2, y + (t - 6 - 9 * sc) / 2 - sc, sc, c, on ? DARK : DIM);
  }
  y += t + 2 * FW_CHAR_H;
  if (found >= 0 && !strcmp(mp[found], s))
    snprintf(buf, sizeof buf, "%ld is minimal prime #%d itself", p, found + 1);
  else snprintf(buf, sizeof buf, "%ld is prime, and minimal prime #%d, %s, is inside it", p,
                found + 1, found >= 0 ? mp[found] : "?");
  fx_ctext(0, y, w, buf, HOT);
  y += 2 * FW_CHAR_H;
  fx_ctext(0, y, w, "any prime with a 2, 3, 5 or 7 holds that digit, a minimal prime by itself;", DIM);
  y += FW_CHAR_H + 4;
  fx_ctext(0, y, w, "the rest are made of 0 1 4 6 8 9 and hold one of the other 22", DIM);
}

static int key(int k)
{
  int st, r = fx_key(k, &st);
  if (st) { long q = step(p, st); if (q) { p = q; return 1; } return 0; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    long n = atol(argv[1]);
    if (n < 2 || n > 999999999) { fprintf(stderr, "usage: fact49x [N]   (N from 2 to 10^9)\n"); return 2; }
    p = okdigits(n) && isprime(n) ? n : step(n, 1);
    if (!p) return 2;
  }
  if (fx_open("fact49x", "twentysix fact 49: the 26 minimal primes")) return 1;
  fw_run(draw, key);
  return 0;
}
