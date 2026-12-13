/* fact46x.c - fact 46 of doc/facts.txt, in an X window.
 *
 *   In 3D, turning in steps of 45 degrees reaches 26 directions: 8
 *   headings, 45 degrees apart, at each of 3 tilts (-45, 0 and +45
 *   degrees), plus straight up and straight down: 8 x 3 + 2 = 26.
 *
 *   ./fact46x       the 26 directions as arrows in a sphere, the circles
 *                   of tilt and the lines of heading drawn on it, seen
 *                   from 20 degrees above; beside it the same directions
 *                   as a map, heading across and tilt down, and the count
 *                   (360/s)(180/s - 1) + 2 for other steps s
 *   ./fact46x N     steps of N degrees (90, 45, 30, 18, 15 or 10)
 *
 * Left and right turn the sphere 15 degrees; up and down (or + and -)
 * change the step; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"

#define ELEV (20 * PI / 180)

static const int STEPS[6] = { 90, 45, 30, 18, 15, 10 };
static int si = 1, turn = 2;            /* step STEPS[si], view turned turn x 15 degrees */
static int cx, cy, R;

static int count(int s) { return 360 / s * (180 / s - 1) + 2; }

/* heading and tilt in degrees to screen x, y; returns depth toward the viewer */
static double proj(double hd, double tl, int *sx, int *sy)
{
  double h = hd * PI / 180, t = tl * PI / 180, a = turn * 15 * PI / 180;
  double x = cos(t) * cos(h), y = cos(t) * sin(h), z = sin(t);
  double x1 = x * cos(a) - y * sin(a), y1 = x * sin(a) + y * cos(a);
  *sx = cx + (int)(R * x1);
  *sy = cy - (int)(R * (y1 * sin(ELEV) + z * cos(ELEV)));
  return -y1 * cos(ELEV) + z * sin(ELEV);
}

static unsigned tiltcol(int t, int s)
{
  if (t == 90 || t == -90) return PURPLE;
  if (t == 0) return HOT;
  if (s == 45) return t > 0 ? BLUEFG : GREENFG;
  return t > 0 ? CYAN : 0x9fdc6f;
}

static void curve(int lat, double v, unsigned front, unsigned back)
{
  int i, px = 0, py = 0, x, y;
  for (i = 0; i <= 120; i++) {
    double d = lat ? proj(i * 3, v, &x, &y) : proj(v, -90 + i * 1.5, &x, &y);
    if (i) fw_line(px, py, x, y, 1, d >= 0 ? front : back);
    px = x; py = y;
  }
}

static void draw(int w, int h)
{
  int s = STEPS[si], top, t, hd, pass, x, y, mx, my, mw, mh, cw, ch, i;
  char buf[160];

  top = fx_head(w, h, "fact 46: in 3D, steps of 45 degrees reach 26 directions: 8 headings x 3 tilts, "
                "plus up and down",
                "left / right: turn the sphere; up / down: the step; escape or q: quit");
  R = (h - top - MARGIN - 3 * FW_CHAR_H) / 2;
  if (R > w / 4) R = w / 4;
  cx = MARGIN + R + 20;
  cy = top + R + 10;

  fw_circle(cx, cy, R, 1, CELL);
  for (t = -90 + s; t < 90; t += s) curve(1, t, t ? 0x3a3f48 : 0x5a4a30, ONE);
  for (hd = 0; hd < 360; hd += s) curve(0, hd, 0x3a3f48, ONE);
  /* arrows, the far ones first and dim */
  for (pass = 0; pass < 2; pass++)
    for (t = -90; t <= 90; t += s)
      for (hd = 0; hd < (t == 90 || t == -90 ? 1 : 360); hd += s) {
        double d = proj(hd, t, &x, &y);
        unsigned c = tiltcol(t, s);
        if ((d >= -1e-9) != pass) continue;
        if (!pass) c = (c >> 1) & 0x7f7f7f;
        fw_line(cx, cy, x, y, pass ? 2 : 1, c);
        fw_disc(x, y, pass ? 5 : 3, c);
      }
  fw_disc(cx, cy, 3, FG);
  snprintf(buf, sizeof buf, "%d directions, steps of %d degrees", count(s), s);
  fx_ctext(cx - R, cy + R + 14, 2 * R, buf, s == 45 ? HOT : FG);

  /* the map: heading across, tilt down */
  mx = cx + R + 50;
  mw = w - MARGIN - mx - 4 * FW_CHAR_W;
  cw = mw / (360 / s);
  if (cw > 40) cw = 40;
  mh = (h - top) / 2 - 2 * FW_CHAR_H;
  ch = mh / (180 / s + 1);
  if (ch > 40) ch = 40;
  my = top + FW_CHAR_H + 6;
  fw_text(mx, top, "heading across, tilt down", DIM);
  for (t = 90, i = 0; t >= -90; t -= s, i++) {
    int ry = my + i * ch, polar = t == 90 || t == -90;
    snprintf(buf, sizeof buf, "%+d", t);
    if (ch >= FW_CHAR_H) fw_text(mx + (360 / s) * cw + 6, ry + (ch - FW_CHAR_H) / 2, t ? buf : "0", DIM);
    if (polar) {
      fw_fill(mx + 1, ry + 1, (360 / s) * cw - 2, ch - 2, tiltcol(t, s));
      if (ch >= FW_CHAR_H) fx_ctext(mx, ry + (ch - FW_CHAR_H) / 2, (360 / s) * cw, t > 0 ? "up: one direction" : "down: one direction", BG);
      continue;
    }
    for (hd = 0; hd < 360; hd += s)
      fw_fill(mx + hd / s * cw + 1, ry + 1, cw - 2, ch - 2, tiltcol(t, s));
  }
  y = my + (180 / s + 1) * ch + 16;
  snprintf(buf, sizeof buf, "%d headings x %d tilt%s + up + down", 360 / s, 180 / s - 1, 180 / s - 1 == 1 ? "" : "s");
  fw_text(mx, y, buf, FG); y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "= %d x %d + 2 = %d", 360 / s, 180 / s - 1, count(s));
  fw_text(mx, y, buf, s == 45 ? HOT : FG); y += 2 * FW_CHAR_H + 4;
  fw_text(mx, y, "(360/s)(180/s - 1) + 2 for other steps s:", DIM); y += FW_CHAR_H + 6;
  for (i = 0; i < 6; i++) {
    snprintf(buf, sizeof buf, "%3d degrees: %4d%s", STEPS[i], count(STEPS[i]),
             STEPS[i] == 90 ? "   the faces of a cube" : STEPS[i] == 45 ? "   <- 26" : "");
    fw_text(mx, y, buf, i == si ? HOT : FG); y += FW_CHAR_H + 3;
  }
  y += FW_CHAR_H;
  fw_text(mx, y, "the same 26 as a cube's neighbours in a grid,", DIM); y += FW_CHAR_H + 3;
  fw_text(mx, y, "with the corners raised from 35.26 to 45 degrees", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_LEFT: turn = (turn + 23) % 24; return 1;
  case FW_RIGHT: turn = (turn + 1) % 24; return 1;
  case FW_UP: case FW_EQUAL: case FW_KP_PLUS: if (si < 5) { si++; return 1; } return 0;
  case FW_DOWN: case FW_MINUS: case FW_KP_MINUS: if (si > 0) { si--; return 1; } return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    int s = atoi(argv[1]);
    for (si = 0; si < 6 && STEPS[si] != s; si++) ;
    if (si == 6) { fprintf(stderr, "usage: fact46x [N]   (N = 90, 45, 30, 18, 15 or 10)\n"); return 2; }
  }
  if (fx_open("fact46x", "twentysix fact 46: 26 directions")) return 1;
  fw_run(draw, key);
  return 0;
}
