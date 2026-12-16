/* fact42x.c - fact 42 of doc/facts.txt, in an X window.
 *
 *   Iron (Z = 26) shines an X-ray line at about 6.4 keV, and in the disk
 *   around a black hole the line is smeared out to lower energies in a
 *   way that measures how fast the black hole spins.
 *
 *   ./fact42x       Moseley's law as bars for calcium to zinc; how low the
 *                   line reaches against the spin; and a disk seen face on
 *                   around a black hole of spin 0.9, coloured by the energy
 *                   the line arrives with from each radius, from its inner
 *                   edge (the ISCO) out to 12 GM/c^2
 *   ./fact42x N     spin N / 1000 (0 to 998)
 *
 * Left and right (or - and +) step the spin by 0.01 (the top is 0.998);
 * escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"

#define LINE 6.40
#define MAXN 998
#define ROUT 12.0

static int n = 900;

static double moseley(int z) { return 13.6e-3 * (z - 1) * (z - 1) * 0.75; }

static double isco(double a)
{
  double z1 = 1 + cbrt(1 - a * a) * (cbrt(1 + a) + cbrt(1 - a));
  double z2 = sqrt(3 * a * a + z1 * z1);
  return 3 + z2 - sqrt((3 - z1) * (3 + z1 + 2 * z2));
}

static double gfac(double r, double a)
{
  double q = pow(r, -1.5);
  return sqrt(1 - 3 / r + 2 * a * q) / (1 + a * q);
}

/* energy 0 .. LINE keV to a colour: dark red, orange, yellow, white */
static unsigned heat(double e)
{
  double t = e / LINE, r, g, b;
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  r = t < 0.4 ? 0.35 + 1.6 * t : 1;
  g = t < 0.3 ? 0.1 : t < 0.8 ? 0.1 + 1.6 * (t - 0.3) : 0.9 + 0.5 * (t - 0.8);
  b = t < 0.7 ? 0.1 : 0.1 + 3 * (t - 0.7);
  if (g > 1) g = 1;
  if (b > 1) b = 1;
  return (unsigned)(r * 255) << 16 | (unsigned)(g * 255) << 8 | (unsigned)(b * 255);
}

static void draw(int w, int h)
{
  static const char *name[] = { "Ca", "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn" };
  double a = n / 1000.0, ri = isco(a), rh = 1 + sqrt(1 - a * a);
  int top, z, i, lw, by, bh, gx0, gy0, gw, gh, cx, cy, R, y;
  char buf[160];

  top = fx_head(w, h, "fact 42: iron, element 26, shines X-rays at 6.4 keV; near a black hole the "
                "line's low wing measures the spin",
                "left / right: spin 0.01 a step; escape or q: quit");
  lw = w / 2 - 2 * MARGIN;

  /* Moseley's law: bars for Z = 20 .. 30 */
  fw_text(MARGIN, top, "K-alpha = 10.2 eV x (Z - 1)^2", DIM);
  bh = (h - top) / 2 - 4 * FW_CHAR_H;
  by = top + FW_CHAR_H + 8 + bh;
  for (z = 20; z <= 30; z++) {
    int bw = lw / 11, x = MARGIN + (z - 20) * bw, hh = (int)(bh * moseley(z) / 9.0);
    fw_fill(x + 2, by - hh, bw - 4, hh, z == 26 ? HOT : BLUE);
    fx_ctext(x, by + 4, bw, name[z - 20], z == 26 ? HOT : DIM);
    snprintf(buf, sizeof buf, "%d", z);
    fx_ctext(x, by + FW_CHAR_H + 6, bw, buf, z == 26 ? HOT : DIM);
    snprintf(buf, sizeof buf, "%.2f", moseley(z));
    fx_ctext(x, by - hh - FW_CHAR_H - 2, bw, buf, z == 26 ? HOT : FG);
  }
  y = by + 2 * FW_CHAR_H + 14;
  fw_text(MARGIN, y, "iron: 10.2 eV x 25^2 = 6.375 keV by the law, measured 6.40", HOT);

  /* lowest energy against spin */
  gx0 = MARGIN + 5 * FW_CHAR_W;
  gw = lw - 5 * FW_CHAR_W;
  gy0 = h - MARGIN - 2 * FW_CHAR_H - 6;
  gh = gy0 - (y + 3 * FW_CHAR_H);
  fw_text(MARGIN, gy0 - gh - FW_CHAR_H - 6, "lowest energy the line arrives with, keV, against the spin", DIM);
  fw_frame(gx0, gy0 - gh, gw, gh, 1, CELL);
  for (i = 0; i <= 6; i += 2) {
    int yy = gy0 - gh * i / 6;
    fw_line(gx0, yy, gx0 + gw, yy, 1, ONE);
    snprintf(buf, sizeof buf, "%d", i);
    fw_text(gx0 - 2 * FW_CHAR_W, yy - FW_CHAR_H / 2, buf, DIM);
  }
  for (i = 0; i <= 10; i += 2) {
    snprintf(buf, sizeof buf, "%.1f", i / 10.0);
    fw_text(gx0 + gw * i / 10 - 9, gy0 + 4, buf, DIM);
  }
  fx_ctext(gx0, gy0 + FW_CHAR_H + 6, gw, "spin a", DIM);
  {
    int px = -1, py = -1;
    for (i = 0; i <= 998; i += 2) {
      double s = i / 1000.0, e = LINE * gfac(isco(s), s);
      int xx = gx0 + (int)(gw * s), yy = gy0 - (int)(gh * e / 6.4);
      if (px >= 0) fw_line(px, py, xx, yy, 2, BLUEFG);
      px = xx; py = yy;
    }
    {
      double e = LINE * gfac(ri, a);
      int xx = gx0 + (int)(gw * a), yy = gy0 - (int)(gh * e / 6.4);
      fw_disc(xx, yy, 5, HOT);
      snprintf(buf, sizeof buf, "%.2f keV", e);
      fw_text(xx < gx0 + gw / 2 ? xx + 8 : xx - 9 * FW_CHAR_W - 4, yy - FW_CHAR_H - 4, buf, HOT);
    }
  }

  /* the disk, face on */
  R = (h - top - MARGIN - 6 * FW_CHAR_H) / 2;
  if (R > w / 4 - MARGIN) R = w / 4 - MARGIN;
  cx = w * 3 / 4;
  cy = top + R + 10;
  for (i = R; i >= 1; i--) {
    double r = ROUT * i / R;
    if (r < ri) break;
    fw_disc(cx, cy, i, heat(LINE * gfac(r, a)));
  }
  fw_disc(cx, cy, (int)(R * ri / ROUT), BG);
  fw_circle(cx, cy, (int)(R * ri / ROUT), 1, DIM);
  fw_disc(cx, cy, (int)(R * rh / ROUT) > 1 ? (int)(R * rh / ROUT) : 1, 0x000000);
  fw_circle(cx, cy, (int)(R * rh / ROUT) > 1 ? (int)(R * rh / ROUT) : 1, 1, PURPLE);
  y = cy + R + 12;
  snprintf(buf, sizeof buf, "spin %.3f: horizon %.2f, inner edge (ISCO) %.2f GM/c^2", a, rh, ri);
  fx_ctext(w / 2, y, w / 2, buf, FG); y += FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "the line from the inner edge: 6.40 x %.3f = %.2f keV", gfac(ri, a), LINE * gfac(ri, a));
  fx_ctext(w / 2, y, w / 2, buf, HOT); y += FW_CHAR_H + 6;
  /* colour key */
  {
    int kx = w / 2 + 40, kw = w / 2 - 46 - MARGIN - fw_textw("6.4 keV");
    for (i = 0; i < kw; i++) fw_fill(kx + i, y, 1, 10, heat(LINE * i / kw));
    fw_text(kx - 4 * FW_CHAR_W, y - 2, "0", DIM);
    fw_text(kx + kw + 6, y - 2, "6.4 keV", DIM);
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step) {
    int m = n + 10 * step;
    if (n == MAXN && step < 0) m = 990;
    if (m > MAXN) m = MAXN;
    if (m < 0) m = 0;
    if (m != n) { n = m; return 1; }
  }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 0 || n > MAXN) { fprintf(stderr, "usage: fact42x [N]   (spin N/1000, N from 0 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact42x", "twentysix fact 42: iron's X-ray line")) return 1;
  fw_run(draw, key);
  return 0;
}
