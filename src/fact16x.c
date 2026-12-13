/* fact16x.c - fact 16 of doc/facts.txt, in an X window.
 *
 *   A cube has 26 proper faces: 8 corners + 12 edges + 6 faces.
 *
 *   ./fact16x       a wireframe cube in 3D with a dot on each of its 26
 *                   proper faces (the middle of each face, each edge and
 *                   each corner) and the 13 axes through the middle that
 *                   join them in pairs: 3 face axes blue, 6 edge axes
 *                   green, 4 corner axes purple. Beside it the 13 axes as
 *                   vectors of -1 0 1, the points of the projective plane
 *                   PG(2,3); space lights up its lines one at a time, the
 *                   4 axes v with a.v = 0 (mod 3) for one a
 *
 * Arrows turn the cube; space shows the next line of PG(2,3), return
 * none; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define EYE 7.0

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREY = 0x2a2e36, PLANE = 0x252c38 };

static const unsigned kcol[4] = { 0, 0x7fb4ff, 0x6fdc6f, 0xc49bff };
static const char *kname[4] = { "", "face", "edge", "corner" };

static int pt[13][3], np;      /* the axes, first nonzero coordinate 1 */
static int line = 0;           /* 0 none, else the line a = pt[line - 1] */
static double yaw = 0.55, pitch = 0.4;

static int weight(const int *v) { return (v[0] != 0) + (v[1] != 0) + (v[2] != 0); }
static int mod3(int x) { return ((x % 3) + 3) % 3; }
static int dot(const int *a, const int *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static int online(int p) { return line && mod3(dot(pt[line - 1], pt[p])) == 0; }

static unsigned shade(unsigned rgb, double f)
{
  unsigned r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
  if (f > 1) f = 1;
  if (f < 0) f = 0;
  return (unsigned)(r * f) << 16 | (unsigned)(g * f) << 8 | (unsigned)(b * f);
}

static int cx, cy;
static double scale;

/* project a point of the cube [-1,1]^3; returns its depth, larger is farther */
static double proj(const double *p, int *x, int *y)
{
  double vx = p[0] * cos(yaw) + p[2] * sin(yaw), vz = -p[0] * sin(yaw) + p[2] * cos(yaw);
  double vy = p[1] * cos(pitch) - vz * sin(pitch), d = p[1] * sin(pitch) + vz * cos(pitch);
  double s = scale * EYE / (EYE + d);
  *x = cx + (int)lround(vx * s);
  *y = cy - (int)lround(vy * s);
  return d;
}

/* a line from a to b, dimmer the farther it is, in 8 pieces */
static void seg(const double *a, const double *b, int t, unsigned rgb)
{
  int i;
  for (i = 0; i < 8; i++) {
    double p[3], q[3], d;
    int x0, y0, x1, y1, j;
    for (j = 0; j < 3; j++) {
      p[j] = a[j] + (b[j] - a[j]) * i / 8.0;
      q[j] = a[j] + (b[j] - a[j]) * (i + 1) / 8.0;
    }
    d = (proj(p, &x0, &y0) + proj(q, &x1, &y1)) / 2;
    fw_line(x0, y0, x1, y1, t, shade(rgb, 0.75 - 0.3 * d));
  }
}

/* the cube cut by the plane a.x = 0, as a polygon in the plane */
static void section(const int *a)
{
  double pts[12][3], ang[12], u[3], v[3], len;
  int n = 0, i, j, xy[24], order[12];
  for (i = 0; i < 12; i++) {        /* edge i: axis i / 4, the others +-1 */
    int ax = i / 4, b = (ax + 1) % 3, c = (ax + 2) % 3;
    double p[3], t;
    p[b] = i & 1 ? 1 : -1;
    p[c] = i & 2 ? 1 : -1;
    if (a[ax] == 0) continue;
    t = -(a[b] * p[b] + a[c] * p[c]) / (double)a[ax];
    if (t < -1 - 1e-9 || t > 1 + 1e-9) continue;
    p[ax] = t;
    for (j = 0; j < n; j++)
      if (fabs(pts[j][0] - p[0]) + fabs(pts[j][1] - p[1]) + fabs(pts[j][2] - p[2]) < 1e-9) break;
    if (j == n) memcpy(pts[n++], p, sizeof p);
  }
  if (n < 3) return;
  /* angles around the middle, in the plane spanned by pts[0] and a x pts[0] */
  memcpy(u, pts[0], sizeof u);
  v[0] = a[1] * u[2] - a[2] * u[1]; v[1] = a[2] * u[0] - a[0] * u[2]; v[2] = a[0] * u[1] - a[1] * u[0];
  len = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  for (i = 0; i < n; i++) {
    ang[i] = atan2((pts[i][0] * v[0] + pts[i][1] * v[1] + pts[i][2] * v[2]) / len,
                   pts[i][0] * u[0] + pts[i][1] * u[1] + pts[i][2] * u[2]);
    order[i] = i;
  }
  for (i = 1; i < n; i++)
    for (j = i; j > 0 && ang[order[j]] < ang[order[j - 1]]; j--) {
      int t = order[j]; order[j] = order[j - 1]; order[j - 1] = t;
    }
  for (i = 0; i < n; i++) proj(pts[order[i]], &xy[2 * i], &xy[2 * i + 1]);
  fw_poly(xy, n, PLANE);
}

static void vecstr(char *buf, const int *v)
{
  sprintf(buf, "(%2d,%2d,%2d)", v[0] == 2 ? -1 : v[0], v[1] == 2 ? -1 : v[1], v[2] == 2 ? -1 : v[2]);
}

static void draw(int w, int h)
{
  static const double corner[8][3] = { { -1, -1, -1 }, { 1, -1, -1 }, { -1, 1, -1 }, { 1, 1, -1 },
                                       { -1, -1, 1 }, { 1, -1, 1 }, { -1, 1, 1 }, { 1, 1, 1 } };
  int top = MARGIN + 3 * (FW_CHAR_H + 4), panel = 48 * FW_CHAR_W, aw, ah, i, j, k, x, y, coplanar = 1;
  int r = 4, odd = 0;
  char buf[200], vb[32];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 16: a cube has 26 proper faces: 8 corners + 12 edges + 6 faces", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "arrows: turn the cube   space: next line of PG(2,3)   "
          "return: no line   escape: quit", DIM);

  if (panel > w / 2) panel = w / 2;
  aw = w - 2 * MARGIN - panel;
  ah = h - top - MARGIN - 2 * FW_CHAR_H;
  cx = MARGIN + aw / 2;
  cy = top + ah / 2;
  scale = (aw < ah ? aw : ah) / 4.4;
  if (scale > 40) r = 5;

  if (line) {
    /* the line is a real plane through the middle if a.v = 0 for all 4,
     * reading -1 as -1 again; otherwise some a.v is 3 or -3 */
    int a[3], v[3];
    for (j = 0; j < 3; j++) a[j] = pt[line - 1][j] == 2 ? -1 : pt[line - 1][j];
    for (i = 0; i < np; i++)
      if (online(i)) {
        for (j = 0; j < 3; j++) v[j] = pt[i][j] == 2 ? -1 : pt[i][j];
        if (dot(a, v) && coplanar) { coplanar = 0; odd = i; }
      }
    if (coplanar) section(a);
  }

  /* the cube's 12 edges */
  for (i = 0; i < 8; i++)
    for (j = 0; j < 3; j++)
      if (!(i >> j & 1)) seg(corner[i], corner[i | 1 << j], 1, FG);

  /* the 13 axes, the far ones first, and their 26 ends */
  for (k = 0; k < 2; k++)
    for (i = 0; i < np; i++) {
      double a[3], b[3];
      int x0, y0, x1, y1, lit = !line || online(i), wk = weight(pt[i]);
      unsigned c = lit ? kcol[wk] : GREY;
      double d0, d1;
      for (j = 0; j < 3; j++) { b[j] = pt[i][j] == 2 ? -1 : pt[i][j]; a[j] = -b[j]; }
      d0 = proj(a, &x0, &y0);
      d1 = proj(b, &x1, &y1);
      if (k == 0) { seg(a, b, line && lit ? 3 : 2, c); continue; }
      fw_disc(x0, y0, r + (d0 < 0), shade(c, 0.75 - 0.3 * d0));
      fw_circle(x0, y0, r + 2, 1, shade(HOT, 0.9 - 0.35 * d0));
      fw_disc(x1, y1, r + (d1 < 0), shade(c, 0.75 - 0.3 * d1));
      fw_circle(x1, y1, r + 2, 1, shade(HOT, 0.9 - 0.35 * d1));
    }
  fw_disc(cx, cy, 3, FG);

  /* the counts and the 13 points on the right */
  x = w - MARGIN - panel + 2 * FW_CHAR_W;
  y = top;
  fw_text(x, y, "the proper faces, a ring on each:", DIM);
  y += FW_CHAR_H + 6;
  fw_text(x, y, "8 corners + 12 edges + 6 faces =", FG);
  fw_fill(x + 33 * FW_CHAR_W - 3, y - 2, 2 * FW_CHAR_W + 6, FW_CHAR_H + 4, HOT);
  fw_text(x + 33 * FW_CHAR_W, y, "26", DARK);
  y += FW_CHAR_H + 6;
  fw_text(x, y, "joined in pairs through the middle:", DIM);
  y += FW_CHAR_H + 6;
  fw_text(x, y, "3 face + 6 edge + 4 corner axes = 13", FG);
  y += 2 * FW_CHAR_H + 4;
  fw_text(x, y, "with -1 = 2 they are the 13 points of the", DIM);
  fw_text(x, y + FW_CHAR_H + 2, "projective plane PG(2,3) over F3:", DIM);
  y += 2 * FW_CHAR_H + 10;
  for (k = 1; k <= 3; k++)
    for (i = 0; i < np; i++) {
      int lit = online(i);
      if (weight(pt[i]) != k) continue;
      vecstr(vb, pt[i]);
      snprintf(buf, sizeof buf, "%s %s axis", vb, kname[k]);
      fw_fill(x, y + 2, 10, 10, !line || lit ? kcol[k] : GREY);
      if (line == i + 1) fw_frame(x - 3, y - 2, ((int)strlen(buf) + 3) * FW_CHAR_W + 6, FW_CHAR_H + 4, 1, FG);
      fw_text(x + 3 * FW_CHAR_W, y, buf, !line || lit ? FG : DIM);
      if (lit) fw_text(x + 3 * FW_CHAR_W + ((int)strlen(buf) + 2) * FW_CHAR_W, y, "<", FG);
      y += FW_CHAR_H + 4;
    }
  y += FW_CHAR_H;
  if (line) {
    vecstr(vb, pt[line - 1]);
    snprintf(buf, sizeof buf, "line %d of 13: the 4 axes v with", line);
    fw_text(x, y, buf, FG);
    snprintf(buf, sizeof buf, "a.v = 0 (mod 3) for a = %s, framed", vb);
    fw_text(x, y + FW_CHAR_H + 3, buf, FG);
    if (coplanar) fw_text(x, y + 2 * (FW_CHAR_H + 3), "here also a real plane through the middle", DIM);
    else {
      char ob[32];
      int a[3], v[3];
      for (j = 0; j < 3; j++) {
        a[j] = pt[line - 1][j] == 2 ? -1 : pt[line - 1][j];
        v[j] = pt[odd][j] == 2 ? -1 : pt[odd][j];
      }
      vecstr(ob, pt[odd]);
      snprintf(buf, sizeof buf, "not a real plane: a.v = %d for v = %s", dot(a, v), ob);
      fw_text(x, y + 2 * (FW_CHAR_H + 3), buf, DIM);
    }
  } else {
    fw_text(x, y, "13 lines of 4 points; every two points", DIM);
    fw_text(x, y + FW_CHAR_H + 3, "lie on exactly one line (space)", DIM);
  }

  fw_text(MARGIN, h - MARGIN - FW_CHAR_H, "each step of -1, 0 or 1 from the middle, not all 0, "
          "points at one face, edge or corner: 3^3 - 1 = 26", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_LEFT: yaw -= 0.15; return 1;
  case FW_RIGHT: yaw += 0.15; return 1;
  case FW_UP: if (pitch < 1.5) pitch += 0.15; return 1;
  case FW_DOWN: if (pitch > -1.5) pitch -= 0.15; return 1;
  case FW_SPACE: line = line % 13 + 1; return 1;
  case FW_RETURN: line = 0; return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int s;
  (void)argv;
  if (argc > 1) {
    fputs("usage: fact16x\n", stderr);
    return 2;
  }
  for (s = 1; s < 27; s++) {     /* first nonzero coordinate (x, then y, z) is 1 */
    int d[3] = { s % 3, s / 3 % 3, s / 9 };
    int lead = d[0] ? d[0] : d[1] ? d[1] : d[2];
    if (lead == 1) memcpy(pt[np++], d, sizeof d);
  }
  if (fw_open("twentysix fact 16: the 26 faces of a cube", 1000, 640)) {
    fputs("fact16x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
