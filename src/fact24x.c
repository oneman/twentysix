/* fact24x.c - fact 24 of doc/facts.txt, in an X window.
 *
 *   Earth's spin axis precesses with a cycle of about 26,000 years; the
 *   current rate gives 25,772 years.
 *
 *   ./fact24x       left, the sky round the ecliptic pole as seen looking
 *                   up: the circle (radius = the obliquity, 23.44 degrees)
 *                   the north celestial pole goes round once in 25,772
 *                   years, ticked every 1,000 years, with the pole now
 *                   and the pole stars at the dates the source gives, and
 *                   a cursor N years from now; right, the Earth from the
 *                   side, its tilted axis sweeping the same cone
 *   ./fact24x N     start the cursor N years from now (-26000 to 26000)
 *
 * Source: https://en.wikipedia.org/wiki/Axial_precession (rate 5028.796195
 * arcseconds per century, obliquity 23.43928 degrees, pole stars). Only
 * the pole's place on its circle at those dates is drawn, not star
 * positions. Now = J2000. Left and right (or - and +) move the cursor by
 * 500 years; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define RATE (5028.796195 / 100)        /* arcseconds per year */
#define OBL 23.43928                    /* degrees */
#define PI 3.14159265358979323846
#define TSTEP 500
#define TMAX 26000

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a, GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f,
       BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff };

static int cur = 0;          /* years from now */

static const struct { int t0, t1; const char *name, *when; } STAR[] = {
  { -5000, -5000, "Thuban", "3000 BC" },
  { -3500, -1500, "Kochab", "1500 BC - AD 500" },
  { 0, 0, "Polaris", "now; again ~AD 27,800" },
  { 3200, 3200, "Gamma Cephei", "in ~3,200 years" },
  { 11000, 11000, "toward Vega", "in ~11,000 years" },
  { 25800, 25800, "", "" },
};

/* screen angle (radians, counterclockwise from 3 o'clock) of the pole t
 * years from now: now at the top, turning clockwise as seen looking up */
static double ang(double t) { return PI / 2 - t * RATE / 3600 * PI / 180; }

static double dist(double t)
{
  double e = OBL * PI / 180, a = t * RATE / 3600 * PI / 180;
  return acos(cos(e) * cos(e) + sin(e) * sin(e) * cos(a)) * 180 / PI;
}

static void pt(int cx, int cy, double r, double t, int *x, int *y)
{
  *x = cx + (int)lround(r * cos(ang(t)));
  *y = cy - (int)lround(r * sin(ang(t)));
}

static void sky(int cx, int cy, int r)
{
  int t, x, y, x1, y1, i;
  char buf[80];
  double outer;

  /* the cone's circle: one turn, 25,772 years */
  fw_circle(cx, cy, r, 2, HOT);
  for (t = -26000; t <= 26000; t += 1000) {
    int big = t % 5000 == 0, len = big ? 10 : 5;
    if (t < -25000 || t > 25000) continue;
    pt(cx, cy, r - len, t, &x, &y);
    pt(cx, cy, r + len, t, &x1, &y1);
    fw_line(x, y, x1, y1, 1, big ? FG : DIM);
    if (big && t > 0 && t < 25772) {
      snprintf(buf, sizeof buf, "+%d", t);
      pt(cx, cy, r - 36, t, &x, &y);
      fw_text(x - (int)strlen(buf) * FW_CHAR_W / 2, y - FW_CHAR_H / 2, buf, DIM);
    }
  }
  /* the ecliptic pole */
  fw_line(cx - 6, cy, cx + 6, cy, 1, DIM);
  fw_line(cx, cy - 6, cx, cy + 6, 1, DIM);
  fw_text(cx - 7 * FW_CHAR_W, cy + 8, "ecliptic pole", DIM);
  /* the radius: the obliquity */
  fw_line(cx, cy, cx - (int)(r * 0.707), cy + (int)(r * 0.707), 1, GRID);
  fw_text(cx - (int)(r * 0.35) - 7 * FW_CHAR_W, cy + (int)(r * 0.35), "23.44 deg", DIM);
  /* from now to the cursor */
  if (cur) {
    int n = abs(cur) / 100, lx, ly;
    pt(cx, cy, r, 0, &lx, &ly);
    for (i = 1; i <= n; i++) {
      pt(cx, cy, r, (double)cur * i / n, &x, &y);
      fw_line(lx, ly, x, y, 5, BLUEFG);
      lx = x; ly = y;
    }
  }
  /* the pole stars at the source's dates */
  outer = r + 16;
  for (i = 0; i < (int)(sizeof STAR / sizeof STAR[0]); i++) {
    int len = (int)(strlen(STAR[i].when) > strlen(STAR[i].name) ? strlen(STAR[i].when)
                    : strlen(STAR[i].name)) * FW_CHAR_W, tx, ty;
    double tm = (STAR[i].t0 + STAR[i].t1) / 2.0, c;
    if (STAR[i].t1 > STAR[i].t0) {
      int lx, ly, k;
      pt(cx, cy, r, STAR[i].t0, &lx, &ly);
      for (k = 1; k <= 20; k++) {
        pt(cx, cy, r, STAR[i].t0 + (STAR[i].t1 - STAR[i].t0) * k / 20.0, &x, &y);
        fw_line(lx, ly, x, y, 4, GREENFG);
        lx = x; ly = y;
      }
    } else {
      pt(cx, cy, r, tm, &x, &y);
      fw_disc(x, y, 5, GREENFG);
    }
    if (i == 5) continue;                     /* beside Polaris now */
    c = cos(ang(tm));
    pt(cx, cy, outer, tm, &tx, &ty);
    if (c < -0.2) tx -= len;
    else if (c < 0.2) tx -= len / 2;
    ty += sin(ang(tm)) > 0.2 ? -2 * FW_CHAR_H - 2 : sin(ang(tm)) < -0.2 ? 0 : -FW_CHAR_H;
    fw_text(tx, ty, STAR[i].name, GREENFG);
    fw_text(tx, ty + FW_CHAR_H + 2, STAR[i].when, DIM);
  }
  /* the cursor */
  pt(cx, cy, r, cur, &x, &y);
  fw_disc(x, y, 7, FG);
  fw_disc(x, y, 4, BLUE);
}

/* the Earth from the side, axis tilted OBL from the ecliptic's normal,
 * its north end on a circle seen a little from above */
static void side(int cx, int cy, int rr)
{
  double e = OBL * PI / 180, v = 18 * PI / 180, L = rr * 1.9;
  int i, lx = 0, ly = 0, x, y;
  double phi = ang(cur) - PI / 2;     /* now: tilted to the right */
#define SX(a, b, c) (cx + (int)((a) * L))
#define SY(a, b, c) (cy - (int)(((c) * cos(v) + (b) * sin(v)) * L))
  fw_line(cx - 2 * rr, cy, cx + 2 * rr, cy, 1, GRID);
  fw_text(cx + 2 * rr - 8 * FW_CHAR_W, cy + 4, "ecliptic", DIM);
  for (i = cy - (int)(L * 1.15); i < cy + (int)(L * 1.1); i += 8) fw_line(cx, i, cx, i + 3, 1, DIM);
  /* the circle the axis tip runs round, back half first */
  for (i = 0; i <= 72; i++) {
    double a = 2 * PI * i / 72, X = sin(e) * cos(a), Y = sin(e) * sin(a), Z = cos(e);
    x = SX(X, Y, Z); y = SY(X, Y, Z);
    if (i) fw_line(lx, ly, x, y, 2, sin(a) > 0 ? 0x7a5a2a : HOT);
    lx = x; ly = y;
  }
  fw_disc(cx, cy, rr, BLUE);
  fw_circle(cx, cy, rr, 1, BLUEFG);
  {
    double X = sin(e) * cos(phi), Y = sin(e) * sin(phi), Z = cos(e);
    fw_line(SX(-X, -Y, -Z), SY(-X, -Y, -Z), SX(X, Y, Z), SY(X, Y, Z), 3, FG);
    fw_disc(SX(X, Y, Z), SY(X, Y, Z), 5, FG);
  }
  fw_text(cx + 8, cy - (int)(L * 1.15), "ecliptic pole", DIM);
  fw_text(cx - 2 * rr, cy - (int)(L * 1.15), "axis tilted", FG);
  fw_text(cx - 2 * rr, cy - (int)(L * 1.15) + FW_CHAR_H + 2, "23.44 deg", FG);
#undef SX
#undef SY
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), sz, cx, cy, r, rx, y;
  double turn = cur * RATE / 3600;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 24: Earth's spin axis precesses with a cycle of about 26,000 "
          "years; the current rate gives 25,772 years", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "the north celestial pole on the sky, looking up   "
          "left/right: 500 years   escape/q: quit", DIM);

  sz = h - top - MARGIN;
  if (sz > (w - 2 * MARGIN) * 62 / 100) sz = (w - 2 * MARGIN) * 62 / 100;
  cx = MARGIN + sz / 2 + 20;
  cy = top + sz / 2;
  r = sz / 2 - 6 * FW_CHAR_H;
  if (r > 10) sky(cx, cy, r);

  rx = MARGIN + sz + 50;
  y = top;
  fw_text(rx, y, "rate 5028.796195\" per century (IAU)", FG);
  fw_text(rx, y + FW_CHAR_H + 4, "   = 50.288\" a year, 1 deg in 71.6 years", DIM);
  fw_fill(rx - 3, y + 2 * (FW_CHAR_H + 4) + 2, 40 * FW_CHAR_W + 6, FW_CHAR_H + 4, HOT);
  fw_text(rx, y + 2 * (FW_CHAR_H + 4) + 4, "360 x 3600\" / 50.288\" = 25,772 years", DARK);
  y += 4 * (FW_CHAR_H + 4);
  snprintf(buf, sizeof buf, "cursor: %+d years from now", cur);
  fw_text(rx, y, buf, BLUEFG);
  snprintf(buf, sizeof buf, "turned %.1f deg (%.3f of a turn),", turn, turn / 360);
  fw_text(rx, y + FW_CHAR_H + 4, buf, FG);
  snprintf(buf, sizeof buf, "%.1f deg from where the pole is now", dist(cur));
  fw_text(rx, y + 2 * (FW_CHAR_H + 4), buf, FG);
  y += 3 * (FW_CHAR_H + 4) + 8;
  if (w - MARGIN - rx > 160 && h - MARGIN - y > 160) {
    int rr = (h - MARGIN - y) / 6;
    if (rr > (w - MARGIN - rx) / 5) rr = (w - MARGIN - rx) / 5;
    side(rx + (w - MARGIN - rx) / 2, y + (h - MARGIN - y) * 58 / 100, rr);
  }
  fw_text(rx, h - MARGIN - 2 * FW_CHAR_H - 4, "green: pole stars at the source's dates", GREENFG);
  fw_text(rx, h - MARGIN - FW_CHAR_H, "source: en.wikipedia.org/wiki/Axial_precession", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (cur + TSTEP <= TMAX) { cur += TSTEP; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (cur - TSTEP >= -TMAX) { cur -= TSTEP; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < -TMAX || v > TMAX) {
      fprintf(stderr, "usage: fact24x [N]   (N years from now, %d to %d)\n", -TMAX, TMAX);
      return 2;
    }
    cur = v;
  }
  if (fw_open("twentysix fact 24: precession of the Earth's axis", 1000, 640)) {
    fputs("fact24x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
