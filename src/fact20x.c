/* fact20x.c - fact 20 of doc/facts.txt, in an X window.
 *
 *   The exceptional Lie group F4 has dimension 52 = 2 x 26 and a
 *   26-dimensional fundamental representation.
 *
 *   ./fact20x       on the left the 3x3 Hermitian matrix over the octonions
 *                   (the Albert algebra, 27 numbers): 3 real numbers on the
 *                   diagonal, an octonion of 8 numbers in each of the 3
 *                   cells above it, the cells below their conjugates; the
 *                   trace 0 fixes the last diagonal number, and the other
 *                   26 are numbered. On the right the 48 roots of F4
 *                   projected to the plane where the Coxeter element turns
 *                   by 30 degrees, 12-fold symmetric: the 24 long roots
 *                   green, the 24 short ones orange, which with 0 twice are
 *                   the 26 weights of the 26-dimensional representation;
 *                   under it the Dynkin diagram with the dimension of each
 *                   fundamental representation, 52 1274 273 26
 *
 * Space turns the roots in 4D (out of that plane), return turns them
 * back, tab shows or hides the edges between nearest roots; escape or q
 * quits. Source: https://en.wikipedia.org/wiki/F4_(mathematics)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define PI 3.14159265358979

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREY = 0x2a2e36, GREEN = 0x2f6b3f, LGREEN = 0x6fdc6f, BLUE = 0x2f4f7f, LBLUE = 0x7fb4ff,
       EDGE = 0x262b33 };

static double root[48][4], plane[2][4];
static int turn = 0, edges = 0;

static double dot(const double *a, const double *b)
{
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

static void roots(void)
{
  int i, j, s, n = 0;
  memset(root, 0, sizeof root);
  for (i = 0; i < 4; i++) { root[n++][i] = 1; root[n++][i] = -1; }
  for (i = 0; i < 4; i++)
    for (j = i + 1; j < 4; j++)
      for (s = 0; s < 4; s++, n++) { root[n][i] = s & 1 ? -1 : 1; root[n][j] = s & 2 ? -1 : 1; }
  for (s = 0; s < 16; s++, n++)
    for (i = 0; i < 4; i++) root[n][i] = s >> i & 1 ? -0.5 : 0.5;
}

/* the Coxeter plane: the Coxeter element c = s1 s2 s3 s4 turns it by
 * 360/12 degrees; P = sum cos(30 k) c^k projects onto it */
static void coxeter(void)
{
  static const double a[4][4] = { { 0, 1, -1, 0 }, { 0, 0, 1, -1 }, { 0, 0, 0, 1 },
                                  { 0.5, -0.5, -0.5, -0.5 } };
  double x[4] = { 1, 0.3, 0.2, 0.1 }, y[4], u[4] = { 0 }, v[4], len;
  int k, i, j;
  for (k = 0; k < 12; k++) {
    for (i = 0; i < 4; i++) u[i] += cos(2 * PI * k / 12) * x[i];
    for (j = 3; j >= 0; j--) {          /* x = c x: s4 first, s1 last */
      double f = 2 * dot(x, a[j]) / dot(a[j], a[j]);
      for (i = 0; i < 4; i++) x[i] -= f * a[j][i];
    }
  }
  memcpy(y, u, sizeof y);               /* v = c u, then made square to u */
  for (j = 3; j >= 0; j--) {
    double f = 2 * dot(y, a[j]) / dot(a[j], a[j]);
    for (i = 0; i < 4; i++) y[i] -= f * a[j][i];
  }
  len = sqrt(dot(u, u));
  for (i = 0; i < 4; i++) u[i] /= len;
  len = dot(y, u);
  for (i = 0; i < 4; i++) v[i] = y[i] - len * u[i];
  len = sqrt(dot(v, v));
  for (i = 0; i < 4; i++) { plane[0][i] = u[i]; plane[1][i] = v[i] / len; }
}

/* project a root, turned by t steps in the e1-e3 and e2-e4 planes */
static void project(const double *r, double *px, double *py)
{
  double c = cos(turn * PI / 24), s = sin(turn * PI / 24), q[4];
  q[0] = c * r[0] - s * r[2]; q[2] = s * r[0] + c * r[2];
  q[1] = c * r[1] - s * r[3]; q[3] = s * r[1] + c * r[3];
  *px = dot(q, plane[0]);
  *py = dot(q, plane[1]);
}

static void center(int x, int w, int y, const char *s, unsigned rgb)
{
  fw_text(x + (w - (int)strlen(s) * FW_CHAR_W) / 2, y, s, rgb);
}

/* the 3x3 octonionic Hermitian matrix, cell size c, at x0 y0 */
static void matrix(int x0, int y0, int c)
{
  static const char *unit[8] = { "1", "e1", "e2", "e3", "e4", "e5", "e6", "e7" };
  int i, j, k, num = 0, g = c / 12, sub = (c - 2 * g) / 4;
  char buf[16];
  for (i = 0; i < 3; i++)
    for (j = 0; j < 3; j++) {
      int x = x0 + j * c, y = y0 + i * c;
      fw_frame(x + 2, y + 2, c - 4, c - 4, 1, i > j ? GREY : DIM);
      if (i == j) {                     /* a real number */
        int s = c / 3, sx = x + (c - s) / 2, sy = y + (c - s) / 2;
        if (i < 2) {
          fw_fill(sx, sy, s, s, GREEN);
          snprintf(buf, sizeof buf, "%d", ++num);
          center(sx, s, sy + (s - FW_CHAR_H) / 2, buf, FG);
        } else {
          fw_frame(sx, sy, s, s, 1, DIM);
          fw_line(sx + 3, sy + 3, sx + s - 4, sy + s - 4, 1, DIM);
          fw_line(sx + s - 4, sy + 3, sx + 3, sy + s - 4, 1, DIM);
        }
        snprintf(buf, sizeof buf, "%c", "abc"[i]);
        center(x, c, y + 6, i < 2 ? buf : "c = -a - b", i < 2 ? FG : DIM);
      } else if (i < j) {               /* an octonion, 8 real numbers */
        for (k = 0; k < 8; k++) {
          int sx = x + g + (k % 4) * sub, sy = y + c / 2 - sub + (k / 4) * sub;
          fw_fill(sx + 1, sy + 1, sub - 2, sub - 2, BLUE);
          snprintf(buf, sizeof buf, "%d", ++num);
          if (sub > 2 * FW_CHAR_W + 4) center(sx, sub, sy + sub / 2 - FW_CHAR_H + 1, buf, num == 26 ? HOT : FG);
          if (sub > 2 * FW_CHAR_H + 2) center(sx, sub, sy + sub / 2 + 1, unit[k], LBLUE);
        }
        snprintf(buf, sizeof buf, "%c", "xyz"[i + j - 1]);
        center(x, c, y + 6, buf, FG);
      } else {                          /* the conjugate of the one above */
        snprintf(buf, sizeof buf, "%c*", "xyz"[i + j - 1]);
        center(x, c, y + c / 2 - FW_CHAR_H, buf, DIM);
        center(x, c, y + c / 2 + 2, "conjugate", DIM);
      }
    }
  if (num == 26) {                      /* frame the 26th */
    int x = x0 + 2 * c + g + 3 * sub, y = y0 + c + c / 2;
    fw_frame(x - 1, y - 1, sub + 2, sub + 2, 2, HOT);
  }
}

static void draw(int w, int h)
{
  static const long dim[4] = { 52, 1274, 273, 26 };
  int top = MARGIN + 3 * (FW_CHAR_H + 4), bottom = h - MARGIN - 2 * FW_CHAR_H;
  int lw = (w - 3 * MARGIN) / 2, c, x, y, i, j, cx, cy, r, sz;
  double scale, px[48], py[48];
  char buf[160];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 20: the exceptional Lie group F4 has dimension 52 = 2 x 26 "
          "and a 26-dimensional fundamental representation", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "space: turn the roots in 4D   return: back to the "
          "Coxeter plane   tab: edges   escape: quit", DIM);

  /* the matrix on the left */
  c = (bottom - top - 5 * (FW_CHAR_H + 6)) / 3;
  if (c > lw / 3) c = lw / 3;
  if (c < 30) c = 30;
  x = MARGIN + (lw - 3 * c) / 2;
  fw_text(MARGIN, top, "the Albert algebra, 3x3 Hermitian octonion matrices:", DIM);
  matrix(x, top + FW_CHAR_H + 8, c);
  y = top + FW_CHAR_H + 8 + 3 * c + 10;
  fw_text(MARGIN, y, "3 real numbers on the diagonal + 3 octonions x 8 = 27", FG);
  fw_text(MARGIN, y + FW_CHAR_H + 6, "trace a + b + c = 0 fixes one: 27 - 1 =", FG);
  fw_fill(MARGIN + 40 * FW_CHAR_W - 3, y + FW_CHAR_H + 4, 2 * FW_CHAR_W + 6, FW_CHAR_H + 4, HOT);
  fw_text(MARGIN + 40 * FW_CHAR_W, y + FW_CHAR_H + 6, "26", DARK);
  fw_text(MARGIN, y + 2 * (FW_CHAR_H + 6), "F4 is the symmetry group of this algebra; it acts", DIM);
  fw_text(MARGIN, y + 3 * (FW_CHAR_H + 6), "on the 26 trace-free numbers", DIM);

  /* the roots on the right */
  x = 2 * MARGIN + lw;
  fw_text(x, top, "the 48 roots of F4 in R^4, seen in a plane:", DIM);
  sz = bottom - top - FW_CHAR_H - 8 - 5 * FW_CHAR_H;
  if (sz > lw - 20 * FW_CHAR_W) sz = lw - 20 * FW_CHAR_W;
  cx = x + sz / 2;
  cy = top + FW_CHAR_H + 8 + sz / 2;
  scale = sz / 2 / 1.55;
  r = sz > 300 ? 5 : 3;
  for (i = 0; i < 48; i++) project(root[i], &px[i], &py[i]);
  if (edges)
    for (i = 0; i < 48; i++)
      for (j = i + 1; j < 48; j++) {
        double li = dot(root[i], root[i]), lj = dot(root[j], root[j]), d[4];
        int k;
        for (k = 0; k < 4; k++) d[k] = root[i][k] - root[j][k];
        if (fabs(li - lj) < 1e-9 && fabs(dot(d, d) - li) < 1e-9)   /* the two 24-cells */
          fw_line(cx + (int)lround(px[i] * scale), cy - (int)lround(py[i] * scale),
                  cx + (int)lround(px[j] * scale), cy - (int)lround(py[j] * scale), 1,
                  li > 1.5 ? EDGE : 0x3a3226);
      }
  if (!turn)                          /* the 4 rings of 12 */
    for (i = 0; i < 48; i++) {
      int rr = (int)lround(sqrt(px[i] * px[i] + py[i] * py[i]) * scale);
      fw_circle(cx, cy, rr, 1, GREY);
    }
  for (i = 0; i < 48; i++) {
    int sx = cx + (int)lround(px[i] * scale), sy = cy - (int)lround(py[i] * scale);
    if (dot(root[i], root[i]) > 1.5) fw_disc(sx, sy, r, LGREEN);
    else { fw_disc(sx, sy, r, HOT); }
  }
  fw_disc(cx, cy, r + 1, HOT);
  fw_circle(cx, cy, r + 4, 1, HOT);
  fw_text(cx + r + 8, cy - FW_CHAR_H / 2, "0 x2", HOT);

  /* the legend */
  x = cx + sz / 2 + 2 * FW_CHAR_W;
  y = top + FW_CHAR_H + 16;
  fw_disc(x + 5, y + 6, 5, LGREEN);
  fw_text(x + 16, y, "24 long roots", FG);
  fw_text(x + 16, y + FW_CHAR_H + 2, "+-e_i +- e_j", DIM);
  y += 3 * (FW_CHAR_H + 4);
  fw_disc(x + 5, y + 6, 5, HOT);
  fw_text(x + 16, y, "24 short roots", FG);
  fw_text(x + 16, y + FW_CHAR_H + 2, "+-e_i and", DIM);
  fw_text(x + 16, y + 2 * (FW_CHAR_H + 2), "(+-1/2,+-1/2,", DIM);
  fw_text(x + 16, y + 3 * (FW_CHAR_H + 2), " +-1/2,+-1/2)", DIM);
  y += 6 * (FW_CHAR_H + 4);
  fw_text(x, y, "48 roots + rank 4", FG);
  fw_text(x, y + FW_CHAR_H + 4, "= 52 = 2 x 26", FG);
  y += 3 * (FW_CHAR_H + 4);
  fw_text(x, y, "24 short + 0 x2", FG);
  fw_text(x, y + FW_CHAR_H + 4, "= the 26 weights", FG);
  fw_text(x, y + 2 * (FW_CHAR_H + 4), "of the smallest", DIM);
  fw_text(x, y + 3 * (FW_CHAR_H + 4), "representation", DIM);

  /* the Dynkin diagram under the roots */
  {
    int gap = (lw - 8 * FW_CHAR_W) / 4, dx = 2 * MARGIN + lw + 4 * FW_CHAR_W + gap / 2;
    int dy = bottom - 3 * FW_CHAR_H;
    if (gap > 90) gap = 90;
    fw_text(2 * MARGIN + lw, dy - FW_CHAR_H / 2, "F4", FG);
    for (i = 0; i < 3; i++) {
      int x0 = dx + i * gap + 7, x1 = dx + (i + 1) * gap - 7;
      if (i == 1) {
        fw_line(x0, dy - 3, x1, dy - 3, 1, FG);
        fw_line(x0, dy + 3, x1, dy + 3, 1, FG);
        fw_line((x0 + x1) / 2 - 5, dy - 7, (x0 + x1) / 2 + 5, dy, 1, FG);
        fw_line((x0 + x1) / 2 - 5, dy + 7, (x0 + x1) / 2 + 5, dy, 1, FG);
      } else fw_line(x0, dy, x1, dy, 1, FG);
    }
    for (i = 0; i < 4; i++) {
      int nx = dx + i * gap;
      fw_disc(nx, dy, 6, i < 2 ? GREEN : 0x7a4f1a);
      fw_circle(nx, dy, 6, 1, i < 2 ? LGREEN : HOT);
      snprintf(buf, sizeof buf, "a%d", i + 1);
      center(nx - 20, 40, dy - FW_CHAR_H - 10, buf, DIM);
      snprintf(buf, sizeof buf, "%ld", dim[i]);
      if (dim[i] == 26)
        fw_fill(nx - FW_CHAR_W - 3, dy + 11, 2 * FW_CHAR_W + 6, FW_CHAR_H + 4, HOT);
      center(nx - 20, 40, dy + 13, buf, dim[i] == 26 ? DARK : FG);
    }
  }

  snprintf(buf, sizeof buf, "under the diagram the dimension of each fundamental representation "
           "(Weyl's formula); the roots turned %.1f degrees in 4D", turn * 7.5);
  if (!turn) snprintf(buf, sizeof buf, "under the diagram the dimension of each fundamental "
                      "representation (Weyl's formula); the roots in 4 rings of 12");
  fw_text(MARGIN, h - MARGIN - FW_CHAR_H, buf, DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_SPACE: turn = (turn + 1) % 48; return 1;
  case FW_RETURN: turn = 0; return 1;
  case FW_TAB: edges = !edges; return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  (void)argv;
  if (argc > 1) {
    fputs("usage: fact20x\n", stderr);
    return 2;
  }
  roots();
  coxeter();
  if (fw_open("twentysix fact 20: F4, 52 = 2 x 26", 1000, 640)) {
    fputs("fact20x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
