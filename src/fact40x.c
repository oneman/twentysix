/* fact40x.c - fact 40 of doc/facts.txt, in an X window.
 *
 *   In the heterotic string the left-moving waves live in 26
 *   dimensions and the right-moving ones in 10; the extra 16 are curled
 *   up on an even self-dual lattice, E8 + E8 or D16+.
 *
 *   ./fact40x       26 = 10 + 16 as rows of cells, and the 240 roots of
 *                   E8 seen along its Coxeter plane: 8 rings of 30. The
 *                   plane is found here by averaging the Coxeter element's
 *                   powers against cos and sin of 2 pi j / 30
 *
 * Escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

static double root[240][8], px[240], py[240];

/* E8 simple roots in the usual coordinates */
static const double S[8][8] = {
  { .5, -.5, -.5, -.5, -.5, -.5, -.5, .5 },
  { 1, 1, 0, 0, 0, 0, 0, 0 }, { -1, 1, 0, 0, 0, 0, 0, 0 }, { 0, -1, 1, 0, 0, 0, 0, 0 },
  { 0, 0, -1, 1, 0, 0, 0, 0 }, { 0, 0, 0, -1, 1, 0, 0, 0 }, { 0, 0, 0, 0, -1, 1, 0, 0 },
  { 0, 0, 0, 0, 0, -1, 1, 0 } };

static double dot(const double *a, const double *b)
{ double s = 0; int i; for (i = 0; i < 8; i++) s += a[i] * b[i]; return s; }

/* v -> product of the reflections in the simple roots (Coxeter element) */
static void coxeter(double *v)
{
  int i, j;
  for (i = 0; i < 8; i++) {
    double d = dot(v, S[i]);         /* each simple root has length^2 2 */
    for (j = 0; j < 8; j++) v[j] -= d * S[i][j];
  }
}

static void project(void)
{
  int n = 0, i, j, m, s, k;
  double v[8], a[8] = { 0 }, b[8] = { 0 }, na, ab;

  for (i = 0; i < 8; i++)
    for (j = i + 1; j < 8; j++)
      for (s = 0; s < 4; s++) {
        memset(root[n], 0, sizeof root[n]);
        root[n][i] = s & 1 ? -1 : 1; root[n][j] = s & 2 ? -1 : 1; n++;
      }
  for (m = 0; m < 256; m++) {
    int neg = 0;
    for (i = 0; i < 8; i++) neg += m >> i & 1;
    if (neg % 2) continue;
    for (i = 0; i < 8; i++) root[n][i] = m >> i & 1 ? -0.5 : 0.5;
    n++;
  }
  /* the plane: sum over j of cos / sin (2 pi j/30) C^j v */
  for (i = 0; i < 8; i++) v[i] = 1.0 / (i + 2);
  for (k = 0; k < 30; k++) {
    for (i = 0; i < 8; i++) { a[i] += cos(2 * PI * k / 30) * v[i]; b[i] += sin(2 * PI * k / 30) * v[i]; }
    coxeter(v);
  }
  na = sqrt(dot(a, a));
  for (i = 0; i < 8; i++) a[i] /= na;
  ab = dot(a, b);
  for (i = 0; i < 8; i++) b[i] -= ab * a[i];
  na = sqrt(dot(b, b));
  for (i = 0; i < 8; i++) b[i] /= na;
  for (i = 0; i < 240; i++) { px[i] = dot(root[i], a); py[i] = dot(root[i], b); }
}

static void cells(int x, int y, int u, int count, unsigned c, const char *label)
{
  int i;
  for (i = 0; i < count; i++) fw_fill(x + i * u + 1, y, u - 2, u - 2, c);
  fw_text(x + 26 * u + 10, y + (u - FW_CHAR_H) / 2, label, FG);
}

static void draw(int w, int h)
{
  int top, u, y, cx, cy, R, i, j, x;
  double maxr = 0;
  char buf[160];

  top = fx_head(w, h, "fact 40: heterotic strings: left movers in 26 dimensions, right movers in 10, "
                "the extra 16 on an even self-dual lattice", "escape or q: quit");
  /* the circle on the right, the cells and words in what is left */
  R = (h - top - MARGIN - 2 * FW_CHAR_H) / 2;
  if (R > w / 4 - 10) R = w / 4 - 10;
  cx = w - MARGIN - R - 10;
  cy = top + R;
  u = (cx - R - 30 - MARGIN - 36 * FW_CHAR_W) / 26;
  if (u > 18) u = 18;
  if (u < 4) u = 4;
  y = top;
  cells(MARGIN, y, u, 26, BLUEFG, "26: left movers, bosonic");
  y += u + 8;
  cells(MARGIN, y, u, 10, HOT, "10: right movers, super");
  for (i = 10; i < 26; i++) fw_frame(MARGIN + i * u + 1, y, u - 2, u - 2, 1, PURPLE);
  y += u + 8;
  for (i = 0; i < 10; i++) fw_frame(MARGIN + i * u + 1, y, u - 2, u - 2, 1, DIM);
  for (i = 10; i < 26; i++) fw_fill(MARGIN + i * u + 1, y, u - 2, u - 2, PURPLE);
  fw_text(MARGIN + 26 * u + 10, y + (u - FW_CHAR_H) / 2, "16 = 26 - 10, a lattice", FG);
  y += u + 24;
  x = MARGIN;
  fw_text(x, y, "even self-dual lattices come in multiples of 8 dimensions;", DIM); y += FW_CHAR_H + 4;
  fw_text(x, y, "in 16 there are just two, each with 480 roots:", DIM); y += FW_CHAR_H + 8;
  fw_text(x, y, "E8 + E8", FG);
  fw_text(x + fw_textw("E8 + E8   "), y, "2 x 240 = 480 roots, + 16 = 496 = 2 x 248", FG);
  y += FW_CHAR_H + 4;
  fw_text(x, y, "D16+", FG);
  fw_text(x + fw_textw("E8 + E8   "), y, "4 x C(16,2) = 480 roots, + 16 = 496 = 32 x 31 / 2", FG);
  y += FW_CHAR_H + 4;
  fw_text(x, y, "gauge groups E8 x E8 and SO(32), both of dimension 496", HOT);

  /* E8's 240 roots in the Coxeter plane */
  for (i = 0; i < 240; i++) if (sqrt(px[i] * px[i] + py[i] * py[i]) > maxr) maxr = sqrt(px[i] * px[i] + py[i] * py[i]);
  /* edges between roots at angle 60 degrees (dot 1) */
  for (i = 0; i < 240; i++)
    for (j = i + 1; j < 240; j++)
      if (fabs(dot(root[i], root[j]) - 1) < 1e-9 && R > 150)
        fw_line(cx + (int)(R * px[i] / maxr), cy - (int)(R * py[i] / maxr),
                cx + (int)(R * px[j] / maxr), cy - (int)(R * py[j] / maxr), 1, 0x23262d);
  for (i = 0; i < 240; i++) {
    double r = sqrt(px[i] * px[i] + py[i] * py[i]) / maxr;
    unsigned c = r > 0.9 ? HOT : r > 0.7 ? PURPLE : r > 0.5 ? BLUEFG : r > 0.3 ? GREENFG : CYAN;
    fw_disc(cx + (int)(R * px[i] / maxr), cy - (int)(R * py[i] / maxr), 3, c);
  }
  snprintf(buf, sizeof buf, "the 240 roots of E8, seen along its Coxeter plane");
  fx_ctext(cx - R, cy + R + 8, 2 * R, buf, DIM);
}

static int key(int k)
{
  int step;
  return fx_key(k, &step) < 0 ? -1 : 0;
}

int main(void)
{
  project();
  if (fx_open("fact40x", "twentysix fact 40: heterotic strings")) return 1;
  fw_run(draw, key);
  return 0;
}
