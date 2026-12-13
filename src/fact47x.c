/* fact47x.c - fact 47 of doc/facts.txt, in an X window.
 *
 *   26 = 2 x 13 is written with the digits 1, 2 and 3, each once; only
 *   26 and 62 = 2 x 31 have prime factors that are.
 *
 *   ./fact47x       the numbers from 2 to 200 as tiles, each with its
 *                   prime factors, lit by how many of the digits 1, 2
 *                   and 3 they use; 26 and 62 use all three, once
 *   ./fact47x N     pick N instead (2 to 200)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define LAST 200

static char fac[LAST + 1][32], show[LAST + 1][32];
static int score[LAST + 1], n = 26;

static void factor(int v, char *out, size_t len)
{
  int p, k = 0;
  out[0] = 0;
  for (p = 2; p * p <= v; p++)
    while (v % p == 0) { k += snprintf(out + k, len - k, "%s%d", k ? "x" : "", p); v /= p; }
  if (v > 1) snprintf(out + k, len - k, "%s%d", k ? "x" : "", v);
}

/* the same with powers: 2^5, 2^2x3 */
static void power(int v, char *out, size_t len)
{
  int p, k = 0, e;
  out[0] = 0;
  for (p = 2; p * p <= v; p++) {
    for (e = 0; v % p == 0; e++) v /= p;
    if (e) k += snprintf(out + k, len - k, e > 1 ? "%s%d^%d" : "%s%d", k ? "x" : "", p, e);
  }
  if (v > 1) snprintf(out + k, len - k, "%s%d", k ? "x" : "", v);
}

/* 3 if the factors use 1, 2 and 3 once each, else the number of those
 * digits used once with no other digit, or -1 if any other digit is used */
static int rate(const char *s)
{
  int d[10] = { 0 }, i, k = 0;
  for (; *s; s++) if (*s >= '0' && *s <= '9') d[*s - '0']++;
  for (i = 0; i < 10; i++) {
    if ((i < 1 || i > 3) && d[i]) return -1;
    if (i >= 1 && i <= 3) { if (d[i] > 1) return -1; k += d[i]; }
  }
  return k;
}

static void draw(int w, int h)
{
  int top, cols = 20, rows = (LAST - 1 + cols - 1) / cols, cw, ch, v, x, y, i;
  char buf[200];
  const char *s;

  snprintf(buf, sizeof buf, n == 26 ? "fact 47: 26 = 2 x 13 uses the digits 1, 2 and 3 once each; "
           "only 26 and 62 = 2 x 31 do" : "%d = %s", n, fac[n]);
  top = fx_head(w, h, buf, "left/right: the number before or after   escape or q: quit");
  cw = (w - 2 * MARGIN) / cols;
  ch = (h - top - 9 * FW_CHAR_H) / rows;
  if (ch > 2 * FW_CHAR_H + 10) ch = 2 * FW_CHAR_H + 10;
  for (v = 2; v <= LAST; v++) {
    int sc = score[v];
    unsigned bg = sc == 3 ? HOT : sc == 2 ? 0x3a3f1c : sc == 1 ? 0x262b22 : CELL;
    x = MARGIN + (v - 2) % cols * cw;
    y = top + (v - 2) / cols * ch;
    fw_fill(x + 1, y + 1, cw - 2, ch - 2, bg);
    if (v == n) fw_frame(x, y, cw, ch, 2, sc == 3 ? FG : HOT);
    snprintf(buf, sizeof buf, "%d", v);
    fx_ctext(x, y + 3, cw, buf, sc == 3 ? DARK : sc >= 1 ? FG : DIM);
    if (ch >= 2 * FW_CHAR_H + 4)
      fx_ctext(x, y + FW_CHAR_H + 5, cw, show[v], sc == 3 ? DARK : sc >= 1 ? GREENFG : DIM);
  }

  /* the chosen number written out big, each digit a tile */
  y = top + rows * ch + 2 * FW_CHAR_H;
  snprintf(buf, sizeof buf, "%d=%s", n, fac[n]);
  for (s = buf, x = MARGIN, i = 0; *s; s++) {
    int t = 2 * FW_CHAR_H;
    if (*s == 'x' || *s == '=') {
      fx_ctext(x, y + t / 2 - FW_CHAR_H / 2, t, *s == 'x' ? "x" : "=", DIM);
      x += t + 4;
      continue;
    }
    {
      int right = s > strchr(buf, '=') && *s >= '1' && *s <= '3';
      char c[2] = { *s, 0 };
      fw_fill(x, y, t, t, right ? (score[n] == 3 ? HOT : GREEN) : s > strchr(buf, '=') ? RED : CELL);
      fx_ctext(x, y + t / 2 - FW_CHAR_H / 2, t, c, right && score[n] == 3 ? DARK : FG);
      x += t + 4;
      i++;
    }
  }
  x = w / 2;
  fw_text(x, y - 4, "primes made of 1, 2, 3, none twice: 2  3  13  23  31", FG);
  fw_text(x, y + FW_CHAR_H + 2, "12 21 32 are not; 123 132 213 231 312 321 are 3 x ...", DIM);
  fw_text(x, y + 2 * FW_CHAR_H + 8, "products using each digit once: 2 x 13 = 26, 2 x 31 = 62", HOT);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 2 && n + step <= LAST) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  int v;
  for (v = 2; v <= LAST; v++) { factor(v, fac[v], sizeof fac[v]); power(v, show[v], sizeof show[v]); score[v] = rate(fac[v]); }
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 2 || n > LAST) { fprintf(stderr, "usage: fact47x [N]   (N from 2 to %d)\n", LAST); return 2; }
  }
  if (fx_open("fact47x", "twentysix fact 47: 2 x 13 uses 1, 2 and 3")) return 1;
  fw_run(draw, key);
  return 0;
}
