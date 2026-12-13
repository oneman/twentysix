/* fact55x.c - fact 55 of doc/facts.txt, in an X window.
 *
 *   1^3/2 + 2^3/4 + 3^3/8 + ... = 26, twice the 13 ways three runners can
 *   finish a race when ties are allowed.
 *
 *   ./fact55x       a bar for each term n^3 / 2^n, n from 1 to 30, and
 *                   the running sum climbing to the line at 26, beside
 *                   the 13 finishes of three runners on podiums
 *   ./fact55x N     the powers n^N / 2^n instead (1 to 8)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

#define TERMS 30

static int k = 3;

static double term(int n)
{
  double p = 1;
  int i;
  for (i = 0; i < k; i++) p *= n;
  for (i = 0; i < n; i++) p /= 2;
  return p;
}

static long total(void)
{
  static const long t[9] = { 1, 2, 6, 26, 150, 1082, 9366, 94586, 1091670 };
  return t[k];
}

static void draw(int w, int h)
{
  int top, n, x, gw, bw, base, gh, i;
  double mx = 0, s = 0, T = total();
  char buf[200];

  if (k == 3) snprintf(buf, sizeof buf, "fact 55: 1^3/2 + 2^3/4 + 3^3/8 + ... = 26, twice the 13 ways "
                       "three runners can finish with ties");
  else snprintf(buf, sizeof buf, "1^%d/2 + 2^%d/4 + 3^%d/8 + ... = %ld = 2 x %ld", k, k, k, total(), total() / 2);
  top = fx_head(w, h, buf, "left/right: the power before or after   escape or q: quit");
  gw = k == 3 ? w * 58 / 100 : w - 2 * MARGIN;
  base = h - 3 * FW_CHAR_H;
  gh = base - top - 2 * FW_CHAR_H;
  bw = (gw - MARGIN) / TERMS;
  for (n = 1; n <= TERMS; n++) if (term(n) > mx) mx = term(n);
  /* the line at the total, then the running sum as steps, then the terms */
  fw_fill(MARGIN, base - gh, TERMS * bw, 2, HOT);
  snprintf(buf, sizeof buf, "%ld", total());
  fw_text(MARGIN + TERMS * bw + 6, base - gh - FW_CHAR_H / 2, buf, HOT);
  for (n = 1; n <= TERMS; n++) {
    double t = term(n);
    int sh0 = (int)(s / T * gh), sh, th = (int)(t / T * gh);
    s += t;
    sh = (int)(s / T * gh);
    x = MARGIN + (n - 1) * bw;
    fw_fill(x + 1, base - sh, bw - 2, sh - sh0, 0x2a3f5f);       /* the piece added */
    fw_fill(x + 1, base - sh0, bw - 2, sh0, 0x1e2633);
    fw_fill(x + bw / 4, base - th, bw / 2, th, BLUEFG);          /* the term itself */
    if (n <= 12 || n % 5 == 0) {
      snprintf(buf, sizeof buf, "%d", n);
      fx_ctext(x, base + 6, bw, buf, DIM);
    }
  }
  fw_fill(MARGIN, base, TERMS * bw, 1, DIM);
  snprintf(buf, sizeof buf, "the terms n^%d/2^n (light) and the sum so far (dark); after 30 terms %.6f", k, s);
  fw_text(MARGIN, base + FW_CHAR_H + 8, buf, DIM);
  (void)mx;

  if (k != 3) return;
  /* the 13 finishes as podiums: A, B, C on steps of height 3 - place */
  {
    static const char *runner = "ABC";
    int f[13][3], m = 0, a, b, c, px = gw + 30, cw, chh, j;
    for (a = 0; a < 3; a++)
      for (b = 0; b < 3; b++)
        for (c = 0; c < 3; c++) {
          int u[3] = { 0 };
          u[a] = u[b] = u[c] = 1;
          if (!u[0] || (u[2] && !u[1])) continue;
          f[m][0] = a; f[m][1] = b; f[m][2] = c; m++;
        }
    fw_text(px, top, "13 finishes of A, B and C, ties allowed:", FG);
    fw_text(px, top + FW_CHAR_H + 4, "6 with no tie, 6 with two tied, 1 all tied", DIM);
    cw = (w - MARGIN - px) / 3;
    chh = (base - top - 3 * FW_CHAR_H) / 5;
    for (i = 0; i < m; i++) {
      int ox = px + i % 3 * cw, oy = top + 3 * FW_CHAR_H + i / 3 * chh, step = (chh - FW_CHAR_H - 8) / 3, sw = (cw - 16) / 3;
      int ties = (f[i][0] == f[i][1]) + (f[i][1] == f[i][2]) + (f[i][0] == f[i][2]);
      for (j = 0; j < 3; j++) {
        int hgt = (3 - f[i][j]) * step, xx = ox + j * sw;
        char s2[2] = { runner[j], 0 };
        fw_fill(xx + 1, oy + chh - 6 - hgt, sw - 2, hgt, ties == 3 ? HOT : ties ? GREEN : BLUE);
        fx_ctext(xx, oy + chh - 6 - hgt - FW_CHAR_H - 2, sw, s2, FG);
      }
    }
    fw_text(px, base + FW_CHAR_H + 8, "2 x 13 = 26", HOT);
  }
}

static int key(int kc)
{
  int step, r = fx_key(kc, &step);
  if (step && k + step >= 1 && k + step <= 8) { k += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    k = atoi(argv[1]);
    if (k < 1 || k > 8) { fprintf(stderr, "usage: fact55x [N]   (N from 1 to 8)\n"); return 2; }
  }
  if (fx_open("fact55x", "twentysix fact 55: sum n^3 / 2^n = 26")) return 1;
  fw_run(draw, key);
  return 0;
}
