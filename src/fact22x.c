/* fact22x.c - fact 22 of doc/facts.txt, in an X window.
 *
 *   Iron-56, with 26 protons and 30 neutrons, has the lowest mass per
 *   nucleon of any nuclide.
 *
 *   ./fact22x       left, binding energy per nucleon against mass number
 *                   A from the semi-empirical mass formula (at the most
 *                   bound Z), rising by fusion to a peak in the iron group
 *                   and falling towards fission, with iron-56 marked and a
 *                   cursor at A; right, the peak close up with the measured
 *                   values of Fe-56, Fe-58 and Ni-62, and under it the mass
 *                   per nucleon, lowest for Fe-56
 *   ./fact22x A     start the cursor at mass number A (2 to 250)
 *
 * Formula and constants as in fact22.c; measured values from
 * https://en.wikipedia.org/wiki/Iron-56 and .../Nickel-62. Left and right
 * (or - and +) move the cursor; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define AMAX 250
#define MH 938.78307      /* MeV, hydrogen atom (CODATA) */
#define MN 939.56542      /* MeV, neutron (CODATA) */

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a, GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f,
       BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff };

static double ba[AMAX + 1];   /* the formula's B/A at the best Z */
static int bz[AMAX + 1];
static int cur = 56;

/* measured: B/A from the Nickel-62 page; Ni-60 has only M/A there */
static const struct { const char *name; int z, a; double ba, ma; } M[] = {
  { "Fe-56", 26, 56, 8.7903, 930.412 }, { "Fe-58", 26, 58, 8.7922, 0 },
  { "Ni-60", 28, 60, 0, 930.420 }, { "Ni-62", 28, 62, 8.7945, 930.417 } };

static double semf(int a, int z, double *t)
{
  int n = a - z;
  double v[5];
  v[0] = 15.8 * a;
  v[1] = -18.3 * pow(a, 2.0 / 3);
  v[2] = -0.714 * z * (z - 1) / cbrt(a);
  v[3] = -23.2 * (double)(a - 2 * z) * (a - 2 * z) / a;
  v[4] = (z % 2 == 0 && n % 2 == 0) ? 12 / sqrt(a) : (z % 2 && n % 2) ? -12 / sqrt(a) : 0;
  if (t) memcpy(t, v, sizeof v);
  return v[0] + v[1] + v[2] + v[3] + v[4];
}

static double massper(int i)
{
  double b = M[i].ba;
  if (!b) b = (M[i].z * MH + (M[i].a - M[i].z) * MN) / M[i].a - M[i].ma;
  return (M[i].z * MH + (M[i].a - M[i].z) * MN) / M[i].a - b;
}

struct plot { int x, y, w, h; double a0, a1, v0, v1; };
static int PX(const struct plot *p, double a) { return p->x + (int)((a - p->a0) / (p->a1 - p->a0) * p->w); }
static int PY(const struct plot *p, double v) { return p->y + (int)((p->v1 - v) / (p->v1 - p->v0) * p->h); }

static void axes(const struct plot *p, double astep, double vstep, const char *fmt)
{
  double a, v;
  char buf[32];
  for (v = ceil(p->v0 / vstep - 1e-9) * vstep; v <= p->v1 + 1e-9; v += vstep) {
    fw_line(p->x, PY(p, v), p->x + p->w, PY(p, v), 1, GRID);
    snprintf(buf, sizeof buf, fmt, fabs(v) < 1e-9 ? 0.0 : v);
    fw_text(p->x - 6 - (int)strlen(buf) * FW_CHAR_W, PY(p, v) - FW_CHAR_H / 2, buf, DIM);
  }
  for (a = ceil(p->a0 / astep) * astep; a <= p->a1 + 1e-9; a += astep) {
    fw_line(PX(p, a), p->y + p->h, PX(p, a), p->y + p->h + 4, 1, DIM);
    snprintf(buf, sizeof buf, "%g", a);
    fw_text(PX(p, a) - (int)strlen(buf) * FW_CHAR_W / 2, p->y + p->h + 6, buf, DIM);
  }
  fw_frame(p->x, p->y, p->w + 1, p->h + 1, 1, GRID);
}

/* a line through the even A, the odd A (no pairing term) as dots */
static void curve(const struct plot *p, int a0, int a1, int r)
{
  int a, lx = 0, ly = 0;
  for (a = a0; a <= a1; a++) {
    int x = PX(p, a), y = PY(p, ba[a]);
    if (ba[a] < p->v0 || ba[a] > p->v1) { if (a % 2 == 0) lx = 0; continue; }
    if (a % 2) { if (r) fw_disc(x, y, r, BLUE); continue; }
    if (lx) fw_line(lx, ly, x, y, 2, BLUEFG);
    if (r) fw_disc(x, y, r, BLUEFG);
    lx = x; ly = y;
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), lw = (w - 2 * MARGIN) * 60 / 100, i, y, rx, rw;
  struct plot p, q;
  double t[5];
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 22: iron-56, with 26 protons and 30 neutrons, has the lowest "
          "mass per nucleon of any nuclide", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "binding energy per nucleon, semi-empirical mass "
          "formula and measured   left/right: A   escape/q: quit", DIM);

  /* the whole curve */
  p.x = MARGIN + 40; p.y = top + FW_CHAR_H + 8; p.w = lw - 40; p.h = h - p.y - MARGIN - 7 * (FW_CHAR_H + 4);
  p.a0 = 0; p.a1 = AMAX; p.v0 = 0; p.v1 = 9.5;
  fw_text(MARGIN, top, "B/A (MeV) against mass number A, at the most bound Z", FG);
  axes(&p, 50, 1, "%.0f");
  fw_text(p.x + p.w - 2 * FW_CHAR_W, p.y + p.h + 6 + FW_CHAR_H, "A", DIM);
  curve(&p, 6, AMAX, 0);
  fw_text(PX(&p, 12), PY(&p, 3), "fusion releases", GREENFG);
  fw_text(PX(&p, 12), PY(&p, 3) + FW_CHAR_H + 2, "energy  -->", GREENFG);
  fw_text(p.x + p.w - 22 * FW_CHAR_W, PY(&p, 6.5), "<--  fission releases", GREENFG);
  fw_text(p.x + p.w - 22 * FW_CHAR_W, PY(&p, 6.5) + FW_CHAR_H + 2, "     energy", GREENFG);
  /* iron-56 and the cursor */
  fw_line(PX(&p, 56), PY(&p, 8.7903) - 14, PX(&p, 56), p.y + p.h, 1, HOT);
  fw_disc(PX(&p, 56), PY(&p, 8.7903), 5, HOT);
  fw_text(PX(&p, 56) + 8, PY(&p, 8.7903) - FW_CHAR_H - 10, "iron-56: 8.79 MeV", HOT);
  if (cur != 56) {
    fw_line(PX(&p, cur), p.y, PX(&p, cur), p.y + p.h, 1, DIM);
    fw_disc(PX(&p, cur), PY(&p, ba[cur]), 4, FG);
  }

  /* the cursor's terms */
  semf(cur, bz[cur], t);
  y = p.y + p.h + 2 * FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "A = %d, Z = %d, N = %d (the formula's most bound Z):", cur,
           bz[cur], cur - bz[cur]);
  fw_text(MARGIN, y, buf, cur == 56 ? HOT : FG);
  snprintf(buf, sizeof buf, "volume %+.1f  surface %+.1f  Coulomb %+.1f  asymmetry %+.1f  "
           "pairing %+.1f MeV", t[0], t[1], t[2], t[3], t[4]);
  fw_text(MARGIN, y + FW_CHAR_H + 4, buf, DIM);
  snprintf(buf, sizeof buf, "B = %.1f MeV, B/A = %.4f MeV%s", ba[cur] * cur, ba[cur],
           cur == 56 ? "   (measured: 8.7903)" : "");
  fw_text(MARGIN, y + 2 * (FW_CHAR_H + 4), buf, FG);
  fw_text(MARGIN, y + 3 * (FW_CHAR_H + 4) + 4, "formula: 15.8 A - 18.3 A^(2/3) - 0.714 Z(Z-1)/A^(1/3)"
          " - 23.2 (A-2Z)^2/A +- 12/A^(1/2)", DIM);

  /* the peak close up */
  rx = MARGIN + lw + 60;
  rw = w - MARGIN - rx;
  q.x = rx; q.y = top + FW_CHAR_H + 8; q.w = rw; q.h = (h - top) * 40 / 100;
  q.a0 = 44; q.a1 = 72; q.v0 = 8.68; q.v1 = 8.82;
  fw_text(rx - 50, top, "the peak: formula (line) and measured", FG);
  if (rw > 80 && q.h > 60) {
    axes(&q, 4, 0.02, "%.2f");
    curve(&q, 44, 72, 2);
    for (i = 0; i < 4; i++) {
      int x, yy, hot = i == 0, tx, ty;
      double b = M[i].ba;
      if (!b) continue;
      x = PX(&q, M[i].a); yy = PY(&q, b);
      fw_disc(x, yy, hot ? 6 : 5, hot ? HOT : GREENFG);
      snprintf(buf, sizeof buf, "%s %.4f", M[i].name, b);
      tx = i == 0 ? x - 10 - (int)strlen(buf) * FW_CHAR_W : i == 1 ? x - (int)strlen(buf) * FW_CHAR_W / 2 : x + 9;
      ty = i == 1 ? yy - FW_CHAR_H - 8 : yy - FW_CHAR_H / 2;
      fw_text(tx, ty, buf, hot ? HOT : GREENFG);
    }
    fw_text(q.x + 6, q.y + q.h - FW_CHAR_H - 4, "big dots: measured   small: odd A", GREENFG);
  }

  /* mass per nucleon */
  y = q.y + q.h + 2 * FW_CHAR_H + 10;
  fw_text(rx - 50, y, "mass per nucleon, MeV/c^2 (above 930.40)", FG);
  y += FW_CHAR_H + 8;
  {
    int bh = (h - MARGIN - y - 3 * (FW_CHAR_H + 4)) / 4, bx = rx + 6 * FW_CHAR_W - 50, bw = w - MARGIN - bx - 9 * FW_CHAR_W;
    if (bh > 26) bh = 26;
    for (i = 0; i < 4 && bh > 6; i++) {
      double m = massper(i);
      int len = (int)((m - 930.40) / 0.025 * bw), hot = i == 0;
      fw_text(rx - 50, y + i * (bh + 4) + (bh - FW_CHAR_H) / 2, M[i].name, hot ? HOT : FG);
      fw_fill(bx, y + i * (bh + 4), len, bh, hot ? HOT : BLUE);
      snprintf(buf, sizeof buf, "%.4f", m);
      fw_text(bx + len + 6, y + i * (bh + 4) + (bh - FW_CHAR_H) / 2, buf, hot ? HOT : BLUEFG);
    }
    y += 4 * (bh + 4) + 6;
    fw_text(rx - 50, y, "(Z m(1H) + N m(n))/A - B/A: Ni-62 has more", DIM);
    fw_text(rx - 50, y + FW_CHAR_H + 4, "of the heavier neutrons, so Fe-56 is lightest", DIM);
  }
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (cur < AMAX) { cur++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (cur > 2) { cur--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int a, z;
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 2 || v > AMAX) {
      fprintf(stderr, "usage: fact22x [A]   (A from 2 to %d)\n", AMAX);
      return 2;
    }
    cur = v;
  }
  for (a = 2; a <= AMAX; a++) {
    bz[a] = 1;
    for (z = 1; z < a; z++)
      if (semf(a, z, NULL) > semf(a, bz[a], NULL)) bz[a] = z;
    ba[a] = semf(a, bz[a], NULL) / a;
  }
  if (fw_open("twentysix fact 22: iron-56", 1000, 640)) {
    fputs("fact22x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
