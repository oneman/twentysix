/* fact23x.c - fact 23 of doc/facts.txt, in an X window.
 *
 *   Aluminium-26 is radioactive, with a half-life of about 717,000 years,
 *   and decays to stable magnesium-26.
 *
 *   ./fact23x       left, the fraction of aluminium-26 left (orange) and
 *                   of magnesium-26 made (blue) over 5 million years, the
 *                   half-lives marked where the curve halves again; right,
 *                   260 atoms, each with its own decay time drawn from the
 *                   same law, aluminium until it decays and magnesium
 *                   after; a time cursor reads off both
 *   ./fact23x N     start the cursor at N years (0 to 5,000,000)
 *
 * Source: https://en.wikipedia.org/wiki/Aluminium-26 (half-life 717,000
 * years, 1809 keV gamma line, HEAO-3 1984, Ceres and Vesta). Left and
 * right (or - and +) move the cursor by a tenth of a half-life; escape or
 * q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define HALF 717000.0
#define TMAX 5e6
#define COLS 26
#define ROWS 10

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff };

static double cur = HALF;
static double tdecay[COLS * ROWS];

static double left(double t) { return pow(2, -t / HALF); }

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), lw = (w - 2 * MARGIN) * 58 / 100, px, py, pw, ph,
      i, k, lx = 0, ly = 0, mx = 0, my = 0, n = 0, rx, rw, cell, gy;
  char buf[200];
#define X(t) (px + (int)((t) / TMAX * pw))
#define Y(f) (py + (int)((1 - (f)) * ph))

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 23: aluminium-26 is radioactive, with a half-life of about "
          "717,000 years, and decays to stable magnesium-26", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "N(t) = N0 2^(-t/717000 yr)   left/right: move the "
          "time by a tenth of a half-life   escape/q: quit", DIM);

  px = MARGIN + 40; py = top + FW_CHAR_H + 10; pw = lw - 40;
  ph = h - py - MARGIN - 5 * (FW_CHAR_H + 6);
  fw_text(MARGIN, top, "fraction of the atoms against time (million years)", FG);
  for (i = 0; i <= 4; i++) {
    double f = i / 4.0;
    fw_line(px, Y(f), px + pw, Y(f), 1, GRID);
    snprintf(buf, sizeof buf, "%.2f", f);
    fw_text(px - 6 - 4 * FW_CHAR_W, Y(f) - FW_CHAR_H / 2, buf, DIM);
  }
  for (i = 0; i <= 5; i++) {
    snprintf(buf, sizeof buf, "%d", i);
    fw_line(X(i * 1e6), py + ph, X(i * 1e6), py + ph + 4, 1, DIM);
    fw_text(X(i * 1e6) - FW_CHAR_W / 2, py + ph + 6, buf, DIM);
  }
  fw_text(px + pw - 3 * FW_CHAR_W, py + ph + 6 + FW_CHAR_H, "Myr", DIM);
  /* whole half-lives */
  for (k = 1; k * HALF <= TMAX; k++) {
    int x = X(k * HALF);
    for (i = Y(left(k * HALF)); i < py + ph; i += 6) fw_line(x, i, x, i + 2, 1, DIM);
    if (k <= 3) fw_line(px, Y(left(k * HALF)), x, Y(left(k * HALF)), 1, k == 1 ? DIM : GRID);
    snprintf(buf, sizeof buf, k == 1 ? "T" : "%dT", k);
    fw_text(x - (int)strlen(buf) * FW_CHAR_W / 2, py + ph - FW_CHAR_H - 4, buf, DIM);
  }
  fw_text(X(HALF) + 30, Y(0.5) + 6, "half left after T = 717,000 years", FG);
  /* the curves */
  for (i = 0; i <= pw; i++) {
    double t = TMAX * i / pw, f = left(t);
    int x = px + i;
    if (i) {
      fw_line(lx, ly, x, Y(f), 2, HOT);
      fw_line(mx, my, x, Y(1 - f), 2, BLUEFG);
    }
    lx = x; ly = Y(f); mx = x; my = Y(1 - f);
  }
  fw_text(X(0.15e6), Y(0.97) - FW_CHAR_H, "Al-26", HOT);
  fw_text(X(4.3e6), Y(0.97) + 6, "Mg-26", BLUEFG);
  /* the cursor */
  fw_line(X(cur), py, X(cur), py + ph, 1, FG);
  fw_disc(X(cur), Y(left(cur)), 5, HOT);
  fw_disc(X(cur), Y(1 - left(cur)), 5, BLUEFG);

  snprintf(buf, sizeof buf, "t = %.0f years = %.2f half-lives = %.3f Myr", cur, cur / HALF,
           cur / 1e6);
  k = py + ph + 2 * FW_CHAR_H + 6;
  fw_text(MARGIN, k, buf, FG);
  snprintf(buf, sizeof buf, "aluminium-26 left: %.4f   magnesium-26 made: %.4f", left(cur),
           1 - left(cur));
  fw_text(MARGIN, k + FW_CHAR_H + 6, buf, HOT);
  fw_text(MARGIN, k + 2 * (FW_CHAR_H + 6), "decay constant ln 2 / T = 9.667e-7 per year, "
          "mean life T / ln 2 = 1,034,412 years", DIM);

  /* the atoms */
  rx = MARGIN + lw + 30;
  rw = w - MARGIN - rx;
  cell = rw / COLS;
  if (cell * ROWS > ph) cell = ph / ROWS;
  for (i = 0; i < COLS * ROWS; i++) n += tdecay[i] > cur;
  snprintf(buf, sizeof buf, "260 atoms: %d aluminium-26, %d magnesium-26", n, COLS * ROWS - n);
  fw_text(rx, top, buf, FG);
  gy = py;
  if (cell >= 3) {
    for (i = 0; i < COLS * ROWS; i++) {
      int cx = rx + (i % COLS) * cell + cell / 2, cy = gy + (i / COLS) * cell + cell / 2;
      int al = tdecay[i] > cur, r = cell / 2 - 1 > 1 ? cell / 2 - 1 : 1;
      fw_disc(cx, cy, r, al ? HOT : BLUE);
    }
    k = gy + ROWS * cell + 12;
    fw_text(rx, k, "each atom decays at its own random time;", DIM);
    fw_text(rx, k + FW_CHAR_H + 4, "together they follow the curve", DIM);
    k += 2 * (FW_CHAR_H + 4) + 14;
    fw_text(rx, k, "26 = 13 protons + 13 neutrons", HOT);
    fw_text(rx, k + FW_CHAR_H + 4, "  -> 12 protons + 14 neutrons (Mg-26)", BLUEFG);
    k += 2 * (FW_CHAR_H + 4) + 14;
    fw_text(rx, k, "its 1809 keV gamma line, seen by HEAO-3", FG);
    fw_text(rx, k + FW_CHAR_H + 4, "in 1984, was the first gamma emission", FG);
    fw_text(rx, k + 2 * (FW_CHAR_H + 4), "seen from the Galactic Centre; its heat", FG);
    fw_text(rx, k + 3 * (FW_CHAR_H + 4), "melted early planetesimals (Ceres, Vesta)", FG);
    fw_text(rx, k + 4 * (FW_CHAR_H + 4) + 4, "source: en.wikipedia.org/wiki/Aluminium-26", DIM);
  }
#undef X
#undef Y
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (cur + HALF / 10 <= TMAX) { cur += HALF / 10; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (cur > 0) { cur = cur - HALF / 10 < 0 ? 0 : cur - HALF / 10; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  unsigned long long s = 26;
  int i;
  if (argc > 1) {
    char *end;
    double t = strtod(argv[1], &end);
    if (*end || end == argv[1] || !(t >= 0 && t <= TMAX)) {
      fputs("usage: fact23x [N]   (N years, 0 to 5000000)\n", stderr);
      return 2;
    }
    cur = t;
  }
  /* a decay time for each atom: t = -T log2(u), u uniform in (0, 1) */
  for (i = 0; i < COLS * ROWS; i++) {
    double u;
    s = s * 6364136223846793005ULL + 1442695040888963407ULL;
    u = ((s >> 11) + 0.5) / 9007199254740992.0;
    tdecay[i] = -HALF * log2(u);
  }
  if (fw_open("twentysix fact 23: aluminium-26", 1000, 640)) {
    fputs("fact23x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
