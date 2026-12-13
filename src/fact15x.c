/* fact15x.c - fact 15 of doc/facts.txt, in an X window.
 *
 *   A cube in a 3D grid has 26 neighbours: 6 across a face, 12 across
 *   an edge and 8 at a corner, 3^3 - 1 = 26.
 *
 *   ./fact15x       the 3x3x3 block of cubes in 3D, pulled apart so the
 *                   middle one shows: the middle cube light, the 6 that
 *                   share a face with it blue, the 12 that share an edge
 *                   green and the 8 that share a corner purple; beside it
 *                   the count 6 + 12 + 8 = 26 = 3^3 - 1
 *   ./fact15x N     the same in N dimensions (1 to 4); in 4 dimensions
 *                   the 3x3x3x3 block is three 3x3x3 blocks side by side,
 *                   one for each value -1 0 1 of the fourth coordinate
 *
 * Left and right (or - and +) step N; up and down tilt the view, space
 * turns it; tab shows one kind of neighbour at a time; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 4
#define HALF 0.28        /* half the side of a small cube, cells 1 apart */
#define EYE 12.0         /* distance of the eye from the middle */

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREY = 0x2a2e36 };

/* the colour of a cell with k coordinates nonzero, k = 0 the middle */
static const unsigned kcol[MAXN + 1] = { 0xd8dee9, 0x7fb4ff, 0x6fdc6f, 0xc49bff, 0x5fd0c8 };
static const char *kname[MAXN + 1] = { "", "a face", "an edge", "a corner", "a corner" };

static int n = 3, only = 0;          /* only: 0 every kind, else k */
static double yaw = 0.6, pitch = 0.45;

static long ipow(long b, int e) { long r = 1; while (e-- > 0) r *= b; return r; }
static long choose(int m, int k)
{
  long r = 1;
  int i;
  for (i = 1; i <= k; i++) r = r * (m - k + i) / i;
  return r;
}

static const char *shares(int k)
{
  static const char *d4[] = { "", "a cube", "a square", "an edge", "a corner" };
  if (n == 4) return d4[k];
  if (n == 3) return kname[k];
  if (n == 2) return k == 1 ? "an edge" : "a corner";
  return "an end";
}

static unsigned shade(unsigned rgb, double f)
{
  unsigned r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
  if (f > 1) f = 1;
  return (unsigned)(r * f) << 16 | (unsigned)(g * f) << 8 | (unsigned)(b * f);
}

/* turn a point of the block into view space: x right, y up, z away */
static void view(const double *p, double *q)
{
  double x = p[0] * cos(yaw) + p[2] * sin(yaw), z = -p[0] * sin(yaw) + p[2] * cos(yaw);
  q[0] = x;
  q[1] = p[1] * cos(pitch) - z * sin(pitch);
  q[2] = p[1] * sin(pitch) + z * cos(pitch);
}

struct cell { double c[3], dist; int k; };

/* one small cube of half side hs around view point c, seen from the eye */
static void cube(const struct cell *cl, double hs, int cx, int cy, double scale)
{
  static const int face[6][4] = { { 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 },
                                  { 2, 6, 7, 3 }, { 0, 4, 6, 2 }, { 1, 3, 7, 5 } };
  static const double nrm[6][3] = { { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 },
                                    { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 } };
  static const double light[3] = { -0.38, 0.6, -0.7 };
  double v[8][3];
  int sx[8], sy[8], i, f;
  unsigned base = only && cl->k && cl->k != only ? GREY : kcol[cl->k];

  for (i = 0; i < 8; i++) {      /* corner i has bit 2 x, bit 1 y, bit 0 z */
    double p[3] = { cl->c[0] + (i & 4 ? hs : -hs), cl->c[1] + (i & 2 ? hs : -hs),
                    cl->c[2] + (i & 1 ? hs : -hs) }, q[3], s;
    view(p, q);
    s = scale * EYE / (EYE + q[2]);
    sx[i] = cx + (int)lround(q[0] * s);
    sy[i] = cy - (int)lround(q[1] * s);
    memcpy(v[i], q, sizeof q);
  }
  for (f = 0; f < 6; f++) {
    double nv[3], mid[3] = { 0, 0, EYE }, dot = 0, lit = 0;
    int xy[8], j;
    view(nrm[f], nv);
    for (j = 0; j < 4; j++) {
      mid[0] += v[face[f][j]][0] / 4; mid[1] += v[face[f][j]][1] / 4;
      mid[2] += v[face[f][j]][2] / 4;
    }
    for (j = 0; j < 3; j++) { dot += nv[j] * mid[j]; lit += nv[j] * light[j]; }
    if (dot >= 0) continue;     /* faces away from the eye */
    for (j = 0; j < 4; j++) { xy[2 * j] = sx[face[f][j]]; xy[2 * j + 1] = sy[face[f][j]]; }
    fw_poly(xy, 4, shade(base, 0.42 + 0.58 * (lit > 0 ? lit : 0)));
    if (hs * scale > 6)
      for (j = 0; j < 4; j++)
        fw_line(xy[2 * j], xy[2 * j + 1], xy[(2 * j + 2) % 8], xy[(2 * j + 3) % 8], 1,
                shade(base, 0.25));
  }
}

static int far_first(const void *a, const void *b)
{
  double d = ((const struct cell *)b)->dist - ((const struct cell *)a)->dist;
  return d > 0 ? 1 : d < 0 ? -1 : 0;
}

/* the 3^m cells of one 3x3x3 block (fewer for n < 3), w the 4th coordinate */
static void block(int w4, int cx, int cy, double scale)
{
  struct cell cl[27];
  int i, nc = 0, m = n < 3 ? n : 3;
  for (i = 0; i < ipow(3, m); i++) {
    double p[3] = { 0, 0, 0 }, q[3];
    int d[3] = { i % 3 - 1, i / 3 % 3 - 1, i / 9 - 1 }, j;
    cl[nc].k = w4 != 0;
    for (j = 0; j < m; j++) { p[j] = d[j]; if (d[j]) cl[nc].k++; }
    view(p, q);
    memcpy(cl[nc].c, p, sizeof p);
    cl[nc].dist = q[0] * q[0] + q[1] * q[1] + (q[2] + EYE) * (q[2] + EYE);
    nc++;
  }
  qsort(cl, nc, sizeof cl[0], far_first);
  for (i = 0; i < nc; i++) {
    int ghost = only && cl[i].k != only && cl[i].k != 0;
    cube(&cl[i], ghost ? HALF * 0.35 : HALF, cx, cy, scale);
  }
}

static void draw(int w, int h)
{
  long by[MAXN + 1], total = ipow(3, n) - 1;
  int top = MARGIN + 3 * (FW_CHAR_H + 4), panel = 50 * FW_CHAR_W, aw, ah, k, x, y, i;
  double scale;
  char buf[200];

  for (k = 0; k <= n; k++) by[k] = choose(n, k) * ipow(2, k);
  fw_fill(0, 0, w, h, BG);
  if (n == 3)
    snprintf(buf, sizeof buf, "fact 15: a cube in a 3D grid has 26 neighbours: 6 across a "
             "face, 12 across an edge, 8 at a corner, 3^3 - 1 = 26");
  else
    snprintf(buf, sizeof buf, "a cell in a %dD grid has 3^%d - 1 = %ld neighbours", n, n, total);
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: dimension N   up/down: tilt   "
          "space: turn   tab: one kind at a time   escape: quit", DIM);

  /* the block (or three blocks) on the left */
  if (panel > w / 3) panel = w / 3;
  aw = w - 2 * MARGIN - panel;
  ah = h - top - MARGIN - 2 * FW_CHAR_H;
  if (n < MAXN) {
    scale = (aw < ah ? aw : ah) / (n == 3 ? 5.6 : 4.2);
    block(0, MARGIN + aw / 2, top + ah / 2, scale);
  } else {
    int bw = aw / 3;
    scale = (bw < ah ? bw : ah) / 5.4;
    for (i = 0; i < 3; i++) {
      int cx = MARGIN + bw * i + bw / 2;
      block(i - 1, cx, top + ah / 2, scale);
      snprintf(buf, sizeof buf, "4th coordinate %+d", i - 1);
      if (i == 1) snprintf(buf, sizeof buf, "4th coordinate 0");
      fw_text(cx - (int)strlen(buf) * FW_CHAR_W / 2, top + ah / 2 + (int)(2.7 * scale), buf,
              i == 1 ? FG : DIM);
    }
  }

  /* the count on the right */
  x = w - MARGIN - panel + 2 * FW_CHAR_W;
  y = top + FW_CHAR_H;
  fw_text(x, y, "a neighbour is a step of -1, 0 or 1", DIM);
  fw_text(x, y + FW_CHAR_H + 3, "in each coordinate, not all 0", DIM);
  y += 3 * (FW_CHAR_H + 4);
  fw_fill(x, y, 14, 14, kcol[0]);
  fw_text(x + 22, y + 1, "the middle cell", FG);
  y += 2 * (FW_CHAR_H + 4);
  for (k = 1; k <= n; k++) {
    unsigned c = only && only != k ? GREY : kcol[k];
    fw_fill(x, y, 14, 14, c);
    snprintf(buf, sizeof buf, "%3ld share %s", by[k], shares(k));
    fw_text(x + 22, y + 1, buf, only && only != k ? DIM : FG);
    snprintf(buf, sizeof buf, "%d of %d nonzero: C(%d,%d) x 2^%d = %ld", k, n, n, k, k, by[k]);
    fw_text(x + 22, y + FW_CHAR_H + 5, buf, DIM);
    y += 2 * FW_CHAR_H + 16;
  }
  y += FW_CHAR_H;
  for (k = 1, i = x; k <= n; k++) {
    snprintf(buf, sizeof buf, "%s%ld", k == 1 ? "" : " + ", by[k]);
    fw_text(i, y, buf, FG);
    i += (int)strlen(buf) * FW_CHAR_W;
  }
  fw_text(i, y, " =", FG);
  i += 4 * FW_CHAR_W;
  snprintf(buf, sizeof buf, "%ld", total);
  fw_fill(i - 3, y - 2, (int)strlen(buf) * FW_CHAR_W + 6, FW_CHAR_H + 4, total == 26 ? HOT : GREY);
  fw_text(i, y, buf, total == 26 ? DARK : FG);
  i += (int)strlen(buf) * FW_CHAR_W + 6;
  snprintf(buf, sizeof buf, " = 3^%d - 1", n);
  fw_text(i, y, buf, FG);

  y += 3 * FW_CHAR_H;
  fw_text(x, y, "dimension     1    2    3    4", DIM);
  fw_text(x, y + FW_CHAR_H + 6, "neighbours", DIM);
  for (k = 1; k <= MAXN; k++) {
    int cx = x + (10 + 5 * k) * FW_CHAR_W;
    snprintf(buf, sizeof buf, "%ld", ipow(3, k) - 1);
    if (k == 3) fw_fill(cx - 2, y + FW_CHAR_H + 4, 2 * FW_CHAR_W + 4, FW_CHAR_H + 3, HOT);
    else if (k == n) fw_frame(cx - 3, y + FW_CHAR_H + 3, (int)strlen(buf) * FW_CHAR_W + 6,
                              FW_CHAR_H + 5, 1, FG);
    fw_text(cx, y + FW_CHAR_H + 6, buf, k == 3 ? DARK : FG);
  }
  if (n == 3) {
    y += 4 * FW_CHAR_H;
    fw_text(x, y, "the same 26 are the outside pieces of a", DIM);
    fw_text(x, y + FW_CHAR_H + 3, "3x3x3 puzzle cube: 6 centres, 12 edges,", DIM);
    fw_text(x, y + 2 * (FW_CHAR_H + 3), "8 corners around the hidden middle", DIM);
  }

  if (only)
    snprintf(buf, sizeof buf, "showing the %ld that share %s; tab for the next kind", by[only],
             shares(only));
  else
    snprintf(buf, sizeof buf, "every cell that touches the middle one, even at a corner, "
             "is a neighbour (%ld-connectivity)", total);
  fw_text(MARGIN, h - MARGIN - FW_CHAR_H, buf, DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; only = 0; return 1; }
    return 0;
  case FW_LEFT: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; only = 0; return 1; }
    return 0;
  case FW_UP: if (pitch < 1.5) pitch += 0.15; return 1;
  case FW_DOWN: if (pitch > -1.5) pitch -= 0.15; return 1;
  case FW_SPACE: yaw += 3.14159265358979 / 12; return 1;
  case FW_TAB: only = (only + 1) % (n + 1); return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact15x [N]   (N from 1 to %d dimensions)\n", MAXN);
      return 2;
    }
    n = (int)a;
  }
  if (fw_open("twentysix fact 15: the 26 neighbours of a cube", 1000, 640)) {
    fputs("fact15x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
