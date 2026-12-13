/* fact19x.c - fact 19 of doc/facts.txt, in an X window.
 *
 *   Bosonic string theory works only in 26 spacetime dimensions,
 *   25 of space and 1 of time.
 *
 *   ./fact19x       top left, sum n e^(-n eps) - 1/eps^2 against eps,
 *                   summed term by term at the dots, closing in on -1/12
 *                   as eps -> 0; top right, the normal ordering constant
 *                   a = (D-2)/24 for D = 2 to 30, which is 1 only at 26;
 *                   below, the central charges: one block for each of the
 *                   D dimensions (1 of time, D-1 of space) against the
 *                   ghosts' -26, cancelling only when D = 26
 *   ./fact19x D     start with D dimensions instead (2 to 40)
 *
 * Source for the fact: https://en.wikipedia.org/wiki/Bosonic_string_theory
 * (the anomaly cancels in the critical dimension 26); the numbers are
 * computed, see fact19.c. Left and right (or - and +) step D; escape or
 * q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXD 40

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a, GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f,
       BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff, RED = 0x7f2f2f, REDFG = 0xff7f7f };

static int d = 26;

/* sum n e^(-n eps) - 1/eps^2, term by term */
static double reg(double eps)
{
  long double s = 0, t;
  long n;
  for (n = 1; (t = n * expl(-n * (long double)eps)) > 1e-30L || n * eps < 1; n++) s += t;
  return (double)(s - 1.0L / ((long double)eps * eps));
}

static void panel(int x, int y, int w, int h, const char *title)
{
  fw_frame(x, y, w, h, 1, GRID);
  fw_text(x + 8, y + 6, title, FG);
}

/* the regularized sum against eps from 0 to EMAX */
static void sumplot(int x, int y, int w, int h)
{
  const double EMAX = 3, Y0 = -0.09, Y1 = -0.05;
  int px = x + 70, py = y + 36, pw = w - 70 - 16, ph = h - 36 - 34, i, lx = 0, ly = 0;
  char buf[80];
#define SX(e) (px + (int)((e) / EMAX * pw))
#define SY(v) (py + (int)((Y1 - (v)) / (Y1 - Y0) * ph))
  panel(x, y, w, h, "sum n e^(-n eps) - 1/eps^2  ->  -1/12 as eps -> 0");
  if (pw < 20 || ph < 20) return;
  for (i = 0; i <= 4; i++) {
    double v = Y0 + (Y1 - Y0) * i / 4;
    fw_line(px, SY(v), px + pw, SY(v), 1, GRID);
    snprintf(buf, sizeof buf, "%.2f", v);
    fw_text(px - 8 - (int)strlen(buf) * FW_CHAR_W, SY(v) - FW_CHAR_H / 2, buf, DIM);
  }
  for (i = 0; i <= 3; i++) {
    snprintf(buf, sizeof buf, "%d", i);
    fw_text(SX(i) - FW_CHAR_W / 2, py + ph + 6, buf, DIM);
  }
  fw_text(px + pw - 3 * FW_CHAR_W, py + ph + 6 + FW_CHAR_H, "eps", DIM);
  /* -1/12 */
  fw_line(px, SY(-1.0 / 12), px + pw, SY(-1.0 / 12), 2, HOT);
  fw_text(px + pw - 28 * FW_CHAR_W, SY(-1.0 / 12) - FW_CHAR_H - 4, "-1/12 = -0.083333 = zeta(-1)",
          HOT);
  /* the closed form as a curve, the direct sums as dots */
  for (i = 1; i <= pw; i++) {
    double e = EMAX * i / pw, q = exp(-e);
    int sx = px + i, sy = SY(q / ((1 - q) * (1 - q)) - 1 / (e * e));
    if (lx) fw_line(lx, ly, sx, sy, 2, BLUEFG);
    lx = sx; ly = sy;
  }
  for (i = 1; i <= 15; i++) {
    double e = i * 0.2;
    fw_disc(SX(e), SY(reg(e)), 3, FG);
  }
  fw_disc(SX(0.01), SY(reg(0.01)), 3, FG);
  snprintf(buf, sizeof buf, "eps = 0.01: %.6f", reg(0.01));
  fw_text(px + 10, SY(-1.0 / 12) + 8, buf, FG);
  fw_text(px + pw - 53 * FW_CHAR_W, py + ph - FW_CHAR_H - 6,
          "dots: summed term by term   line: x/(1-x)^2 - 1/eps^2", DIM);
#undef SX
#undef SY
}

/* a = (D-2)/24 for D = 2 .. 30 (or up to d) */
static void aplot(int x, int y, int w, int h)
{
  int top = d > 30 ? d : 30, n = top - 1, px = x + 40, py = y + 30, pw = w - 40 - 16,
      ph = h - 30 - 34, i, bw;
  double amax = (top - 2) / 24.0 + 0.1;
  char buf[80];
  panel(x, y, w, h, "a = (D-2)/24 must be 1 for a massless vector");
  if (pw < 20 || ph < 20) return;
  bw = pw / n;
  for (i = 0; i <= (int)amax; i++) {
    int yy = py + ph - (int)(ph * i / amax);
    fw_line(px, yy, px + pw, yy, 1, i == 1 ? DIM : GRID);
    snprintf(buf, sizeof buf, "%d", i);
    fw_text(px - 6 - FW_CHAR_W, yy - FW_CHAR_H / 2, buf, DIM);
  }
  for (i = 2; i <= top; i++) {
    double a = (i - 2) / 24.0;
    int bh = (int)(ph * a / amax), bx = px + (i - 2) * bw;
    unsigned c = i == 26 ? HOT : i == d ? BLUEFG : BLUE;
    fw_fill(bx + 1, py + ph - bh, bw - 2 > 1 ? bw - 2 : 1, bh, c);
    if ((i % 4 == 2 && (abs(i - d) != 1 || i == 26)) || (i == d && abs(d - 26) != 1)) {
      snprintf(buf, sizeof buf, "%d", i);
      fw_text(bx + bw / 2 - (int)strlen(buf) * FW_CHAR_W / 2, py + ph + 6, buf,
              i == 26 ? HOT : i == d ? BLUEFG : DIM);
    }
  }
  fw_text(px + pw - 3 * FW_CHAR_W, py + ph + 6 + FW_CHAR_H, "D", DIM);
  snprintf(buf, sizeof buf, "D = %d: a = %d/24 = %.4f", d, d - 2, (d - 2) / 24.0);
  fw_text(px + 8, py + 8, buf, d == 26 ? HOT : BLUEFG);
}

/* D blocks of central charge +1 against the ghosts' -26 */
static void charges(int x, int y, int w, int h)
{
  int top = d > 26 ? d : 26, px = x + 120, pw = w - 120 - 16, cw = pw / top, i, by, bh;
  char buf[120];
  panel(x, y, w, h, "central charge: each dimension +1, the ghosts -26");
  if (cw < 2 || h < 70) return;
  bh = (h - 30 - 40) / 2;
  if (bh > 44) bh = 44;
  by = y + 24 + (h - 24 - (2 * bh + 14 + FW_CHAR_H)) / 2;
  fw_line(px + 26 * cw, by - 8, px + 26 * cw, by + 2 * bh + 10, 2, HOT);
  fw_text(px + 26 * cw - FW_CHAR_W, by - 10 - FW_CHAR_H, "26", HOT);
  fw_text(x + 10, by + (bh - FW_CHAR_H) / 2, "matter, c = D", FG);
  for (i = 0; i < d; i++) {
    int bx = px + i * cw;
    fw_fill(bx + 1, by, cw - 2, bh, i ? BLUE : GREEN);
    if (cw >= 3 * FW_CHAR_W) {
      if (i) snprintf(buf, sizeof buf, "x%d", i);
      else snprintf(buf, sizeof buf, "t");
      fw_text(bx + (cw - (int)strlen(buf) * FW_CHAR_W) / 2, by + (bh - FW_CHAR_H) / 2, buf,
              i ? BLUEFG : GREENFG);
    }
  }
  by += bh + 6;
  fw_text(x + 10, by + (bh - FW_CHAR_H) / 2, "ghosts, c = -26", FG);
  fw_fill(px + 1, by, 26 * cw - 2, bh, RED);
  fw_text(px + 8, by + (bh - FW_CHAR_H) / 2, "b, c ghosts: -2(6 x 2^2 - 6 x 2 + 1) = -26", REDFG);
  by += bh + 8;
  if (d == 26) {
    snprintf(buf, sizeof buf, "26 + (-26) = 0: the anomaly cancels - 1 time + 25 space");
    fw_fill(px - 3, by - 2, (int)strlen(buf) * FW_CHAR_W + 6, FW_CHAR_H + 4, HOT);
    fw_text(px, by, buf, DARK);
  } else {
    snprintf(buf, sizeof buf, "%d + (-26) = %d: the anomaly does not cancel", d, d - 26);
    fw_text(px, by, buf, REDFG);
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), gap = 12, cw = w - 2 * MARGIN,
      ch = h - top - MARGIN, h1 = ch * 58 / 100, w1 = (cw - gap) * 55 / 100;
  char buf[160];

  fw_fill(0, 0, w, h, BG);
  if (d == 26)
    fw_text(MARGIN, MARGIN, "fact 19: bosonic string theory works only in 26 spacetime "
            "dimensions, 25 of space and 1 of time", FG);
  else {
    snprintf(buf, sizeof buf, "bosonic string theory in D = %d dimensions: a = %d/24, "
             "central charge %d - 26 = %d", d, d - 2, d, d - 26);
    fw_text(MARGIN, MARGIN, buf, FG);
  }
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "the conformal (Weyl) anomaly cancels only at "
          "D = 26   left/right: D   escape/q: quit", DIM);
  sumplot(MARGIN, top, w1, h1);
  aplot(MARGIN + w1 + gap, top, cw - w1 - gap, h1);
  charges(MARGIN, top + h1 + gap, cw, ch - h1 - gap);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (d < MAXD) { d++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (d > 2) { d--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 2 || v > MAXD) {
      fprintf(stderr, "usage: fact19x [D]   (D from 2 to %d)\n", MAXD);
      return 2;
    }
    d = v;
  }
  if (fw_open("twentysix fact 19: 26 dimensions of the bosonic string", 1000, 640)) {
    fputs("fact19x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
