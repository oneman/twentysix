/* fact14x.c - fact 14 of doc/facts.txt, in an X window.
 *
 *   26 is the 5th cake number: 5 plane cuts divide a cube into at most
 *   26 pieces.
 *
 *   ./fact14x       on the left Pascal's triangle, with the first four
 *                   numbers of row 5 lit: 1 + 5 + 10 + 10 = 26 =
 *                   (5^3 + 5 x 5 + 6) / 6. On the right the 5th cut seen
 *                   face on: the 4 cuts before it cross it in 4 lines,
 *                   which cut it into 1 + 4 + 6 = 11 pieces (row 4's first
 *                   three, lit green), shaded in two colours. Each of them
 *                   splits a piece of the cube, so 4 cuts make 15 pieces
 *                   and 5 make 15 + 11 = 26.
 *   ./fact14x N     N cuts instead (1 to 10)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)
#define ROWS 11
#define MAXN 10

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36 };

static int n = 5;
static long pas[ROWS][ROWS];

static long cake(long k) { return (k * k * k + 5 * k + 6) / 6; }
static long lazy(long k) { return (k * k + k + 2) / 2; }

static void centre(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = fw_textw(s);
  fw_text(x + (w - tw) / 2, y, s, rgb);
}

/* the m = n-1 earlier cuts as lines u.p = c on the unit disc: picked
 * from many pseudo-random tries as the one whose crossings stay well
 * inside and furthest apart from each other and from the other lines
 * (so no two are parallel and no three meet in a point); the first try
 * is lines tangent to a small circle at an odd number of even steps
 * round it, a star that always works */
static double ux[MAXN], uy[MAXN], uc[MAXN];

static double place(int m)
{
  unsigned long seed = 26;
  double best = -1, ax[MAXN], ay[MAXN], ac[MAXN], px[64], py[64], pi = acos(-1);
  int t, i, j, k, np;
  for (t = 0; t < 3000; t++) {
    double score = 1;
    for (i = 0; i < m; i++) {
      double a;
      if (t == 0) {               /* first try a star: lines tangent to a circle */
        int odd = m | 1;            /* at an odd number of even steps */
        a = pi / 2 + 2 * pi * i / odd + 0.3;
        ax[i] = cos(a); ay[i] = sin(a);
        ac[i] = 0.8 * sin(pi / 2 / odd);
        continue;
      }
      seed = seed * 1103515245ul + 12345ul;
      a = pi * (double)((seed >> 8) % 100000) / 100000;
      seed = seed * 1103515245ul + 12345ul;
      ax[i] = cos(a); ay[i] = sin(a);
      ac[i] = 0.55 * ((double)((seed >> 8) % 100000) / 50000 - 1);
    }
    for (np = 0, i = 0; i < m; i++)
      for (j = i + 1; j < m; j++) {
        double det = ax[i] * ay[j] - ay[i] * ax[j], d;
        if (fabs(det) - 0.8 * sin(pi / m) < score) score = fabs(det) - 0.8 * sin(pi / m);
        if (fabs(det) < 1e-9) { score = -9; continue; }
        px[np] = (ac[i] * ay[j] - ay[i] * ac[j]) / det;
        py[np] = (ax[i] * ac[j] - ac[i] * ax[j]) / det;
        d = 0.8 - sqrt(px[np] * px[np] + py[np] * py[np]);
        if (d < score) score = d;
        for (k = 0; k < m; k++)
          if (k != i && k != j && fabs(ax[k] * px[np] + ay[k] * py[np] - ac[k]) < score)
            score = fabs(ax[k] * px[np] + ay[k] * py[np] - ac[k]);
        np++;
      }
    if (score > best) {
      best = score;
      memcpy(ux, ax, sizeof ux); memcpy(uy, ay, sizeof uy); memcpy(uc, ac, sizeof uc);
    }
  }
  return best;
}

/* the disc of cut n, of radius R, with the lines of the cuts before it */
static void disc(int cx, int cy, int R)
{
  int m = n - 1, i, j, y, step = R > 120 ? 2 : 1;

  /* shade each piece by the parity of the lines it lies beyond: two
   * pieces that share an edge differ in one line, so in colour */
  for (y = -R; y < R; y += step) {
    int half = (int)sqrt((double)R * R - (double)(y + step / 2.0) * (y + step / 2.0));
    int x = -half, x0 = x, par0 = -1;
    for (; x <= half; x++) {
      int par = 0;
      if (x < half)
        for (i = 0; i < m; i++) par ^= ux[i] * x + uy[i] * -y > uc[i] * R;
      if (x == half || par != par0) {
        if (par0 >= 0) fw_fill(cx + x0, cy + y, x - x0, step, par0 ? GREEN : BLUE);
        x0 = x; par0 = par;
      }
    }
  }
  for (i = 0; i < m; i++) {       /* the lines, clipped to the disc */
    double px = uc[i] * R * ux[i], py = uc[i] * R * uy[i];
    double t = sqrt((double)R * R - uc[i] * uc[i] * R * R);
    fw_line(cx + (int)lround(px - t * uy[i]), cy - (int)lround(py + t * ux[i]),
            cx + (int)lround(px + t * uy[i]), cy - (int)lround(py - t * ux[i]), 2, FG);
  }
  for (i = 0; i < m; i++)           /* the crossings */
    for (j = i + 1; j < m; j++) {
      double det = ux[i] * uy[j] - uy[i] * ux[j];
      double x = R * (uc[i] * uy[j] - uy[i] * uc[j]) / det;
      double yy = R * (ux[i] * uc[j] - uc[i] * ux[j]) / det;
      fw_disc(cx + (int)lround(x), cy - (int)lround(yy), R > 120 ? 4 : 3, HOT);
    }
  fw_circle(cx, cy, R, 2, DIM);
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * LINE, bottom = 3 * LINE + 8, lw = (w - 3 * MARGIN) / 2;
  int cw, ch, r, k, x, y, R, cx, cy;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 14: 26 is the 5th cake number: 5 plane cuts divide a cube "
          "into at most 26 pieces", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: fewer or more cuts   escape: quit", DIM);

  /* Pascal's triangle, the sums at the right of the two rows */
  fw_text(MARGIN, top, "Pascal's triangle, row n = C(n,0) C(n,1) ... C(n,n):", DIM);
  y = top + LINE + 4;
  cw = (lw - 14 * FW_CHAR_W) / ROWS;
  if (cw > 4 * FW_CHAR_W) cw = 4 * FW_CHAR_W;
  ch = (h - y - bottom - LINE) / ROWS;
  if (ch > FW_CHAR_H + 10) ch = FW_CHAR_H + 10;
  if (ch > cw) ch = cw;
  for (r = 0; r < ROWS; r++) {
    int ry = y + r * ch, x0 = MARGIN + 4 * FW_CHAR_W + (ROWS - 1 - r) * cw / 2;
    snprintf(buf, sizeof buf, "%d", r);
    fw_text(MARGIN, ry + (ch - FW_CHAR_H) / 2, buf, r == n || r == n - 1 ? FG : DIM);
    for (k = 0; k <= r; k++) {
      unsigned bg = CELL, fg = DIM;
      if (r == n && k <= 3) { bg = BLUE; fg = FG; }
      if (r == n - 1 && k <= 2) { bg = GREEN; fg = FG; }
      fw_fill(x0 + k * cw + 1, ry + 1, cw - 2, ch - 2, bg);
      snprintf(buf, sizeof buf, "%ld", pas[r][k]);
      if (fw_textw(buf) <= cw - 2) centre(x0 + k * cw, ry + (ch - FW_CHAR_H) / 2, cw, buf, fg);
    }
    x = x0 + (r + 1) * cw + 8;
    if (x + 24 * FW_CHAR_W > MARGIN + lw) continue;
    if (r == n) {
      snprintf(buf, sizeof buf, "%ld + %ld + %ld + %ld = %ld", pas[r][0], pas[r][1],
               r >= 2 ? pas[r][2] : 0, r >= 3 ? pas[r][3] : 0, cake(n));
      fw_text(x, ry + (ch - FW_CHAR_H) / 2, buf, n == 5 ? HOT : BLUEFG);
    }
    if (r == n - 1) {
      snprintf(buf, sizeof buf, "%ld + %ld + %ld = %ld", pas[r][0], r >= 1 ? pas[r][1] : 0,
               r >= 2 ? pas[r][2] : 0, lazy(n - 1));
      fw_text(x, ry + (ch - FW_CHAR_H) / 2, buf, GREENFG);
    }
  }
  y += ROWS * ch + 8;
  snprintf(buf, sizeof buf, "blue: row %d makes %ld = (n^3 + 5n + 6)/6, the pieces of the "
           "cube from %d cut%s", n, cake(n), n, n > 1 ? "s" : "");
  y += fw_wrap(MARGIN, y, lw, buf, BLUEFG);
  snprintf(buf, sizeof buf, "green: row %d makes %ld, the pieces of cut %d", n - 1, lazy(n - 1), n);
  fw_text(MARGIN, y, buf, GREENFG);

  /* the nth cut, face on */
  x = MARGIN + lw + MARGIN;
  if (n > 1)
    snprintf(buf, sizeof buf, "cut %d seen face on: the %d cut%s before it cross%s it in %d line%s",
             n, n - 1, n > 2 ? "s" : "", n > 2 ? "" : "es", n - 1, n > 2 ? "s" : "");
  else
    snprintf(buf, sizeof buf, "cut 1 seen face on: no cut before it crosses it");
  {
    int extra = fw_wrap(x, top, w - x - MARGIN, buf, DIM) - FW_LINE;   /* if it took two lines */
    top += extra;
  }
  R = (h - top - LINE - bottom - LINE - 16) / 2;
  if (R > (w - x - MARGIN) / 2) R = (w - x - MARGIN) / 2;
  if (R < 10) R = 10;
  cx = x + (w - x - MARGIN) / 2;
  cy = top + LINE + 8 + R;
  disc(cx, cy, R);
  snprintf(buf, sizeof buf, "1 + %d + %d = %ld piece%s: 1, plus 1 a line, plus 1 a crossing",
           n - 1, (n - 1) * (n - 2) / 2, lazy(n - 1), n > 1 ? "s" : "");
  fw_text(x, cy + R + 8, buf, GREENFG);

  /* how they add up */
  y = h - bottom + 4;
  snprintf(buf, sizeof buf, "each piece of cut %d splits one piece of the cube in two: "
           "%d cut%s make%s %ld + %ld = %ld pieces", n, n, n > 1 ? "s" : "", n > 1 ? "" : "s",
           cake(n - 1), lazy(n - 1), cake(n));
  fw_text(MARGIN, y, buf, FG);
  y += LINE;
  x = MARGIN + fw_text(MARGIN, y, "the cake numbers: ", DIM);
  for (k = 0; k <= MAXN; k++) {
    snprintf(buf, sizeof buf, "%ld", cake(k));
    if (k == n) fw_fill(x - 2, y - 1, fw_textw(buf) + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, k == n ? DARK : k == 5 ? HOT : BLUEFG);
    x += (fw_textw(buf) + 2 * FW_CHAR_W);
  }
}

static int key(int c)
{
  switch (c) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; place(n - 1); return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; place(n - 1); return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int r, k;

  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact14x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  for (r = 0; r < ROWS; r++)
    for (k = 0; k <= r; k++) pas[r][k] = k == 0 || k == r ? 1 : pas[r - 1][k - 1] + pas[r - 1][k];
  place(n - 1);
  if (fw_open("twentysix fact 14: 5 cuts make 26 pieces of a cube", FW_W, FW_H)) {
    fputs("fact14x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
