/* fact41x.c - fact 41 of doc/facts.txt, in an X window.
 *
 *   Magnesium-26 is 11.0% of natural magnesium, and the extra
 *   magnesium-26 left by decayed aluminium-26 dates the early solar
 *   system.
 *
 *   ./fact41x       the three isotopes of magnesium as bars, and the
 *                   isochrons: Mg-26/Mg-24 against Al-27/Mg-24 for rocks
 *                   formed 0, 0.5, 1, 2 and 3 million years after the first
 *                   solids, with the minerals of a rock formed 1 million
 *                   years after marked on its line
 *   ./fact41x N     the marked rock formed N thousand years after (0 to
 *                   10000)
 *
 * Left and right (or - and +) step N by 100; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"

#define HALF 717000.0
#define START 5e-5
#define MAXN 10000

static const double MG[3] = { 0.790, 0.100, 0.110 };
static int n = 1000;                         /* thousand years */

static double slope(double years) { return START * pow(0.5, years / HALF); }

static void draw(int w, int h)
{
  int top, i, y, bw, px0, py0, pw, ph, x;
  double base = MG[2] / MG[0], ymax = START * 100 * 1e4 / base, s;
  static const double ages[5] = { 0, 500, 1000, 2000, 3000 };
  char buf[160];

  top = fx_head(w, h, "fact 41: magnesium-26 is 11.0% of natural magnesium, and aluminium-26's "
                "leftover Mg-26 dates the first rocks",
                "left / right: when the marked rock formed, 100 thousand years a step; escape or q: quit");

  /* the isotopes */
  bw = w / 3 - 2 * MARGIN;
  y = top;
  fw_text(MARGIN, y, "natural magnesium", DIM);
  y += FW_CHAR_H + 10;
  for (i = 0; i < 3; i++) {
    int len = (int)(MG[i] * (bw - 8 * FW_CHAR_W));
    snprintf(buf, sizeof buf, "Mg-%d", 24 + i);
    fw_text(MARGIN, y + 4, buf, i == 2 ? HOT : FG);
    fw_fill(MARGIN + 6 * FW_CHAR_W, y, len, FW_CHAR_H + 8, i == 2 ? HOT : BLUE);
    snprintf(buf, sizeof buf, "%.1f%%", MG[i] * 100);
    fw_text(MARGIN + 6 * FW_CHAR_W + len + 6, y + 4, buf, i == 2 ? HOT : FG);
    y += FW_CHAR_H + 16;
  }
  y += 10;
  snprintf(buf, sizeof buf, "Mg-26 / Mg-24 = 11.0 / 79.0 = %.4f", base);
  fw_text(MARGIN, y, buf, FG); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "where no aluminium-26 has decayed", DIM); y += 2 * FW_CHAR_H + 4;
  fw_text(MARGIN, y, "aluminium-26 -> magnesium-26,", FG); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "half-life 717,000 years", FG); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "the first solids: Al-26/Al-27 = 5e-5", FG); y += 2 * FW_CHAR_H + 4;
  fw_text(MARGIN, y, "a mineral rich in aluminium now holds", DIM); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "extra Mg-26 in step with its Al/Mg, so", DIM); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "a rock's minerals fall on a line whose", DIM); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "slope is the Al-26/Al-27 it began with:", DIM); y += FW_CHAR_H + 4;
  fw_text(MARGIN, y, "half as steep, 717,000 years younger", DIM); y += 2 * FW_CHAR_H + 4;
  s = slope(n * 1000.0);
  snprintf(buf, sizeof buf, "marked rock: %d thousand years after", n);
  fw_text(MARGIN, y, buf, HOT); y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "slope 5e-5 x 2^-(%d000 / 717000) = %.3g", n, s);
  if (n == 0) snprintf(buf, sizeof buf, "slope 5e-5");
  fw_text(MARGIN, y, buf, HOT);

  /* the isochrons: x Al-27/Mg-24 from 0 to 100, y the Mg-26 excess in
   * parts per 10,000 of the normal ratio */
  px0 = w / 3 + 6 * FW_CHAR_W + 10;
  pw = w - MARGIN - 10 - fw_textw("first solids") - px0;
  ph = h - top - MARGIN - 3 * FW_CHAR_H - 10;
  py0 = top + ph;
  fw_frame(px0, top, pw, ph, 1, CELL);
  for (i = 0; i <= 5; i++) {
    int gx = px0 + pw * i / 5, gy = py0 - ph * i / 5;
    fw_line(gx, top, gx, py0, 1, ONE);
    fw_line(px0, gy, px0 + pw, gy, 1, ONE);
    snprintf(buf, sizeof buf, "%d", i * 20);
    fw_text(gx - fw_textw(buf) / 2, py0 + 6, buf, DIM);
    snprintf(buf, sizeof buf, "%.4f", base * (1 + ymax * i / 5 / 1e4));
    fw_text(px0 - 6 * FW_CHAR_W - 6, gy - FW_CHAR_H / 2, buf, DIM);
  }
  fx_ctext(px0, py0 + FW_CHAR_H + 10, pw, "Al-27 / Mg-24 of a mineral", DIM);
  fw_text(px0, top - FW_CHAR_H - 6, "Mg-26 / Mg-24", DIM);
  for (i = 0; i < 5; i++) {
    double e = slope(ages[i] * 1000) * 100 * 1e4 / base;
    int ey = py0 - (int)(ph * e / ymax);
    fw_line(px0, py0, px0 + pw, ey, 1, i == 0 ? BLUEFG : DIM);
    snprintf(buf, sizeof buf, ages[i] == 0 ? "first solids" : "%.1f Myr", ages[i] / 1000);
    fw_text(px0 + pw + 6, ey - FW_CHAR_H / 2, buf, i == 0 ? BLUEFG : DIM);
  }
  {
    double e = s * 100 * 1e4 / base;
    int ey = py0 - (int)(ph * e / ymax);
    fw_line(px0, py0, px0 + pw, ey, 2, HOT);
    for (i = 0; i <= 5; i++) {
      double r = 3 + 19.4 * i;              /* a few minerals along the line */
      x = px0 + (int)(pw * r / 100);
      fw_disc(x, py0 - (int)(ph * s * r * 1e4 / base / ymax), 5, HOT);
    }
  }
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + 100 * step >= 0 && n + 100 * step <= MAXN) { n += 100 * step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 0 || n > MAXN) { fprintf(stderr, "usage: fact41x [N]   (N thousand years, 0 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact41x", "twentysix fact 41: magnesium-26")) return 1;
  fw_run(draw, key);
  return 0;
}
