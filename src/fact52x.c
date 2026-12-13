/* fact52x.c - fact 52 of doc/facts.txt, in an X window.
 *
 *   The divisors of 26 multiply to 1 x 2 x 13 x 26 = 676, a palindrome;
 *   26 is the smallest number, not a palindrome nor a prime, that does
 *   this. 49 and 2285 are next.
 *
 *   ./fact52x       the divisors of 26 in pairs, 1 x 26 and 2 x 13, as
 *                   rectangles of area 26, and their product written big
 *                   with each digit matched against its mirror
 *   ./fact52x N     n = N instead (2 to 3000)
 *
 * Left and right (or - and +) step n, and space jumps to the next n that
 * does it; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define MAXN 3000

static int n = 26;
static char prod[400];

static void divprod(int v, char *out)
{
  unsigned char d[400];
  int len = 1, i, k;
  d[0] = 1;
  for (k = 1; k <= v; k++)
    if (v % k == 0) {
      long carry = 0;
      for (i = 0; i < len || carry; i++) {
        long x = (i < len ? d[i] : 0) * (long)k + carry;
        if (i >= 399) break;
        d[i] = x % 10; carry = x / 10;
      }
      if (i > len) len = i;
    }
  for (i = 0; i < len; i++) out[i] = '0' + d[len - 1 - i];
  out[len] = 0;
}

static int pal(const char *s)
{
  int i, k = strlen(s);
  for (i = 0; i < k / 2; i++) if (s[i] != s[k - 1 - i]) return 0;
  return 1;
}

static int isprime(int v)
{
  int p;
  if (v < 2) return 0;
  for (p = 2; p * p <= v; p++) if (v % p == 0) return 0;
  return 1;
}

static int hit(int v)
{
  char s[16], p[400];
  snprintf(s, sizeof s, "%d", v);
  if (pal(s) || isprime(v)) return 0;
  divprod(v, p);
  return pal(p);
}

static void draw(int w, int h)
{
  int top, d, x, y, i, len, t, sc, np = 0, mx, u, bx, ok;
  char buf[500], s[16];

  divprod(n, prod);
  snprintf(s, sizeof s, "%d", n);
  ok = pal(prod);
  if (n == 26) snprintf(buf, sizeof buf, "fact 52: the divisors of 26 multiply to 1 x 2 x 13 x 26 = 676, "
                        "a palindrome; 26 is the first such non-palindrome non-prime");
  else snprintf(buf, sizeof buf, "the divisors of %d multiply to %s%s", n, strlen(prod) > 60 ? "..." : prod,
                ok ? ", a palindrome" : "");
  top = fx_head(w, h, buf, "left/right: n before or after   space: the next that works   escape or q: quit");

  /* divisor pairs d x n/d as rectangles, scaled to fit */
  for (d = 1; d * d <= n; d++) if (n % d == 0) np++;
  mx = n;
  u = (h * 45 / 100 - top) / (mx > 0 ? 1 : 1);
  bx = MARGIN;
  y = top + FW_CHAR_H + 6;
  {
    int area = (h * 40 / 100 - FW_CHAR_H) , wide = (w - 2 * MARGIN) / (np ? np : 1) - 20;
    for (d = 1; d * d <= n; d++) {
      int e, rw, rh;
      double k;
      if (n % d) continue;
      e = n / d;
      /* draw d rows of e cells, fitting in wide x area */
      k = (double)wide / e;
      if (k > (double)area / d) k = (double)area / d;
      if (k > 26) k = 26;
      rw = (int)(k * e); rh = (int)(k * d);
      if (rw < 2) rw = 2;
      if (rh < 2) rh = 2;
      fw_fill(bx, y, rw, rh, d == 1 ? BLUE : GREEN);
      if (k >= 5) {
        for (i = 1; i < e; i++) fw_fill(bx + (int)(i * k), y, 1, rh, BG);
        for (i = 1; i < d; i++) fw_fill(bx, y + (int)(i * k), rw, 1, BG);
      }
      snprintf(buf, sizeof buf, "%d x %d", d, e);
      fw_text(bx, y - FW_CHAR_H - 4, buf, d == 1 ? BLUEFG : GREENFG);
      bx += rw + 24;
      if (bx > w - 60) break;
    }
  }
  (void)u;
  y = top + h * 40 / 100 + 2 * FW_CHAR_H;
  snprintf(buf, sizeof buf, "divisors of %d:", n);
  fw_text(MARGIN, y, buf, DIM);
  x = MARGIN + (int)strlen(buf) * FW_CHAR_W + 8;
  for (d = 1; d <= n; d++)
    if (n % d == 0) {
      snprintf(buf, sizeof buf, "%d", d);
      if (x + (int)strlen(buf) * FW_CHAR_W > w - MARGIN) break;
      fw_text(x, y, buf, FG);
      x += ((int)strlen(buf) + 2) * FW_CHAR_W;
    }

  /* the product big, mirrored digits joined */
  len = strlen(prod);
  t = (w - 2 * MARGIN) / (len + 1);
  if (t > 90) t = 90;
  if (t < 8) t = 8;
  sc = (t - 6) / 9;
  if (sc < 1) sc = 1;
  y += 3 * FW_CHAR_H + (len / 2) * 10;
  x = (w - len * t) / 2;
  for (i = 0; i < len / 2; i++) {
    /* nested brackets, the outermost pair the tallest */
    int a = x + i * t + t / 2, b = x + (len - 1 - i) * t + t / 2, hs = (len / 2 - i) * 10;
    unsigned c = prod[i] == prod[len - 1 - i] ? GREENFG : RED;
    fw_line(a, y - 4, a, y - 4 - hs, 2, c);
    fw_line(b, y - 4, b, y - 4 - hs, 2, c);
    fw_line(a, y - 4 - hs, b, y - 4 - hs, 2, c);
  }
  for (i = 0; i < len; i++) {
    char c[2] = { prod[i], 0 };
    int m = prod[i] == prod[len - 1 - i];
    fw_fill(x + i * t + 2, y, t - 4, t - 4, m ? (ok ? HOT : GREEN) : 0x5a2a2a);
    if (t >= 20) fx_big(x + i * t + 2 + (t - 4 - 5 * sc) / 2, y + (t - 4 - 7 * sc) / 2, sc, c, m && ok ? DARK : FG);
  }
  y += t + 2 * FW_CHAR_H;
  snprintf(buf, sizeof buf, "%s%s", isprime(n) ? "a prime: its divisors multiply to itself" :
           pal(s) ? "a palindrome itself" : ok ? "a palindrome" : "not a palindrome",
           n == 26 ? "   (26 = 2 x 13: (1 x 26) x (2 x 13) = 26 x 26 = 676)" : "");
  fx_ctext(0, y, w, buf, ok ? HOT : DIM);
  fx_ctext(0, y + FW_CHAR_H + 6, w, "non-palindrome non-primes that do it: 26, 49, 2285, ...", FG);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (k == FW_SPACE) {
    int v;
    for (v = n + 1; v <= MAXN; v++) if (hit(v)) { n = v; return 1; }
    for (v = 2; v <= n; v++) if (hit(v)) { n = v; return 1; }
    return 0;
  }
  if (step && n + step >= 2 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 2 || n > MAXN) { fprintf(stderr, "usage: fact52x [N]   (N from 2 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact52x", "twentysix fact 52: 1 x 2 x 13 x 26 = 676")) return 1;
  fw_run(draw, key);
  return 0;
}
