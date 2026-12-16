/* fact30x.c - fact 30 of doc/facts.txt, in an X window.
 *
 *   26 = 3^3 - 1^3, a difference of two cubes.
 *
 *   ./fact30x       a 3 x 3 x 3 block of cubes drawn in 3D with its
 *                   nearest corner cube pulled out and outlined, 26 left;
 *                   beside it the three layers, and under them the
 *                   differences of two cubes up to 400
 *   ./fact30x N     start at N instead, one of those differences
 *
 * Left and right (or - and +) step to the difference before or after;
 * escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXA 12            /* cubes up to 12 x 12 x 12 */
#define MAXV 400

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       TOP = 0x7fb4ff, LEFT = 0x3f6aa8, RIGHT = 0x2f4f7f, HOT = 0xffb347,
       DARK = 0x14161a };

static int vals[256], va[256], vb[256], nv, cur;

static void find(void)
{
  int v, a, b;
  nv = 0;
  for (v = 1; v <= MAXV; v++)
    for (a = 2; a <= MAXA && nv < 256; a++)
      for (b = 1; b < a; b++)
        if (a * a * a - b * b * b == v && (nv == 0 || vals[nv - 1] != v)) {
          vals[nv] = v; va[nv] = a; vb[nv] = b; nv++;
        }
}

/* screen position of grid point (x, y, z) */
static void iso(int ox, int oy, int s, int x, int y, int z, int *px, int *py)
{
  *px = ox + (x - y) * s * 866 / 1000;
  *py = oy + (x + y) * s / 2 - z * s;
}

static void cube(int ox, int oy, int s, int x, int y, int z, int ghost)
{
  int p[8][2], i;
  static const int c[8][3] = { {0,0,0},{1,0,0},{1,1,0},{0,1,0},{0,0,1},{1,0,1},{1,1,1},{0,1,1} };
  for (i = 0; i < 8; i++) iso(ox, oy, s, x + c[i][0], y + c[i][1], z + c[i][2], &p[i][0], &p[i][1]);
  if (ghost) {
    static const int e[12][2] = { {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7} };
    for (i = 0; i < 12; i++)
      fw_line(p[e[i][0]][0], p[e[i][0]][1], p[e[i][1]][0], p[e[i][1]][1], 1, HOT);
    return;
  }
  {
    int top[8] = { p[4][0], p[4][1], p[5][0], p[5][1], p[6][0], p[6][1], p[7][0], p[7][1] };
    int fx[8] = { p[1][0], p[1][1], p[2][0], p[2][1], p[6][0], p[6][1], p[5][0], p[5][1] };
    int fy[8] = { p[3][0], p[3][1], p[2][0], p[2][1], p[6][0], p[6][1], p[7][0], p[7][1] };
    fw_poly(top, 4, TOP);
    fw_poly(fx, 4, RIGHT);
    fw_poly(fy, 4, LEFT);
    if (s >= 10) {
      fw_line(p[4][0], p[4][1], p[5][0], p[5][1], 1, BG);
      fw_line(p[5][0], p[5][1], p[6][0], p[6][1], 1, BG);
      fw_line(p[6][0], p[6][1], p[7][0], p[7][1], 1, BG);
      fw_line(p[7][0], p[7][1], p[4][0], p[4][1], 1, BG);
      fw_line(p[2][0], p[2][1], p[6][0], p[6][1], 1, BG);
      fw_line(p[1][0], p[1][1], p[5][0], p[5][1], 1, BG);
      fw_line(p[3][0], p[3][1], p[7][0], p[7][1], 1, BG);
    }
  }
}

static void draw(int w, int h)
{
  int a = va[cur], b = vb[cur], v = vals[cur], s, ox, oy, x, y, z, sum, l, r, c, u, lx;
  int top = MARGIN + 3 * (FW_CHAR_H + 4), room = h - top - 5 * (FW_CHAR_H + 8);
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  if (v == 26) snprintf(buf, sizeof buf, "fact 30: 26 = 3^3 - 1^3, a difference of two cubes");
  else snprintf(buf, sizeof buf, "%d = %d^3 - %d^3 = %d - %d", v, a, b, a * a * a, b * b * b);
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4,
          "left/right: the difference of cubes before or after   escape or q: quit", DIM);

  /* the block in 3D, the b x b x b corner nearest us left out */
  s = room / (2 * a + 1);
  if (s > (w / 2 - 2 * MARGIN) / (2 * a)) s = (w / 2 - 2 * MARGIN) / (2 * a);
  if (s > 60) s = 60;
  if (s < 3) s = 3;
  ox = MARGIN + a * s * 866 / 1000 + 10;
  oy = top + a * s + 10;
  for (sum = 0; sum <= 3 * (a - 1); sum++)
    for (z = 0; z < a; z++)
      for (y = 0; y < a; y++) {
        x = sum - y - z;
        if (x < 0 || x >= a) continue;
        if (x >= a - b && y >= a - b && z >= a - b) continue;
        cube(ox, oy, s, x, y, z, 0);
      }
  for (z = a - b; z < a; z++)
    for (y = a - b; y < a; y++)
      for (x = a - b; x < a; x++) cube(ox, oy, s, x, y, z, 1);

  /* the layers, top first */
  lx = ox + a * s * 866 / 1000 + 3 * MARGIN;
  u = (w - lx - MARGIN) / (a * a + 2 * (a - 1));
  if (u > room / (a + 3)) u = room / (a + 3);
  if (u > 28) u = 28;
  if (u < 2) u = 2;
  fw_text(lx, top, "layer by layer, top first:", DIM);
  for (l = 0; l < a; l++) {
    int bx = lx + l * (a + 2) * u;
    for (r = 0; r < a; r++)
      for (c = 0; c < a; c++) {
        int out = l < b && r >= a - b && c >= a - b;
        if (out) fw_frame(bx + c * u, top + 24 + r * u, u - 1, u - 1, 1, HOT);
        else fw_fill(bx + c * u, top + 24 + r * u, u - 1, u - 1, LEFT);
      }
    snprintf(buf, sizeof buf, "%d", l < b ? a * a - b * b : a * a);
    fw_text(bx, top + 30 + a * u, buf, l < b ? HOT : FG);
  }
  y = top + 30 + a * u + 2 * FW_CHAR_H;
  snprintf(buf, sizeof buf, "%d layers of %d, less %d x %d x %d = %d - %d = %d", a, a * a, b, b, b,
           a * a * a, b * b * b, v);
  fw_text(lx, y, buf, FG);

  /* every difference of cubes up to MAXV */
  y = h - MARGIN - 3 * (FW_CHAR_H + 6);
  fw_text(MARGIN, y, "the differences of two positive cubes up to 400:", DIM);
  y += FW_CHAR_H + 6;
  x = MARGIN;
  for (l = 0; l < nv; l++) {
    int len = snprintf(buf, sizeof buf, "%d", vals[l]);
    if (x + len * FW_CHAR_W > w - MARGIN) { x = MARGIN; y += FW_CHAR_H + 4; }
    if (l == cur) fw_fill(x - 2, y - 1, len * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, l == cur ? DARK : vals[l] == 26 ? HOT : FG);
    x += (len + 1) * FW_CHAR_W;
  }
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (cur + 1 < nv) { cur++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (cur > 0) { cur--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int want = 26, i;

  find();
  if (argc > 1) want = atoi(argv[1]);
  for (cur = -1, i = 0; i < nv; i++)
    if (vals[i] == want) cur = i;
  if (cur < 0) {
    fprintf(stderr, "fact30x: %s is not a difference of two cubes up to %d\n", argv[1], MAXV);
    return 2;
  }
  if (fw_open("twentysix fact 30: 26 = 3^3 - 1^3", FW_W, FW_H)) {
    fputs("fact30x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
