/* fact43x.c - fact 43 of doc/facts.txt, in an X window.
 *
 *   The Sun is about 26,700 light-years from the black hole at the
 *   centre of the Milky Way.
 *
 *   ./fact43x       a sketch of the Milky Way from above (four spiral
 *                   arms and a bar; the arms are only a sketch, the
 *                   distance is to scale), the Sun 8178 parsecs from
 *                   Sgr A*, and a ruler of 26 marks a thousand light-years
 *                   apart with light from Sgr A* on its way along it
 *   ./fact43x N     the light N thousand years after it left (0 to 27)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"

#define AU 149597870700.0
#define C 299792458.0
#define YEAR (365.25 * 86400)
#define R0 8178.0                 /* parsecs */
#define MAXN 27

static int n = 26;

static double lypc(void) { return AU * 648000 / PI / (C * YEAR); }

static unsigned rnd(unsigned *s) { *s = *s * 1103515245u + 12345u; return *s >> 8 & 0xffff; }

static void draw(int w, int h)
{
  double ly = R0 * lypc(), kly = ly / 1000, scale, sunang = 3.6;
  int top, cx, cy, R, i, sx, sy, y, x;
  unsigned seed = 26;
  char buf[160];

  top = fx_head(w, h, "fact 43: the Sun is about 26,700 light-years from the black hole at the centre of the Milky Way",
                "left / right: a thousand years of the light's trip a step; escape or q: quit");

  /* the galaxy, 15 kpc in radius, on the left */
  R = (h - top - MARGIN - 2 * FW_CHAR_H) / 2;
  cx = MARGIN + R + 10;
  cy = top + R;
  scale = R / 15000.0;                       /* pixels a parsec */
  fw_disc(cx, cy, R, 0x181b22);
  for (i = 0; i < 9000; i++) {
    int arm = i % 4;
    double t = (rnd(&seed) / 65536.0) * 7.0, r = 2600 * exp(0.24 * t), a, dx, dy;
    a = t + arm * PI / 2 + 0.4;
    dx = (rnd(&seed) / 65536.0 - 0.5) * 0.14 * r;
    dy = (rnd(&seed) / 65536.0 - 0.5) * 0.14 * r;
    if (hypot(r * cos(a) + dx, r * sin(a) + dy) > 14800) continue;
    x = cx + (int)(scale * (r * cos(a) + dx));
    y = cy - (int)(scale * (r * sin(a) + dy));
    fw_fill(x, y, 2, 2, r < 3200 ? 0x8f8670 : i % 7 ? 0x4a5870 : 0x9fb8e0);
  }
  for (i = 0; i < 700; i++) {               /* the bar */
    double u = (rnd(&seed) / 65536.0 - 0.5) * 2 * 4400, v = (rnd(&seed) / 65536.0 - 0.5) * 2 * 1100;
    double a = 0.47;                         /* about 27 degrees */
    v *= 1 - fabs(u) / 4400;
    x = cx + (int)(scale * (u * cos(a) - v * sin(a)));
    y = cy - (int)(scale * (u * sin(a) + v * cos(a)));
    fw_fill(x, y, 2, 2, 0x8f8670);
  }
  fw_disc(cx, cy, 4, 0x000000);
  fw_circle(cx, cy, 5, 1, PURPLE);
  fw_text(cx + 8, cy + 6, "Sgr A*", PURPLE);

  /* the Sun and the ruler */
  sx = cx + (int)(scale * R0 * cos(sunang));
  sy = cy - (int)(scale * R0 * sin(sunang));
  fw_line(cx, cy, sx, sy, 1, DIM);
  for (i = 1; i <= 26; i++) {
    double f = i / kly;
    int tx = cx + (int)((sx - cx) * f), ty = cy + (int)((sy - cy) * f);
    fw_disc(tx, ty, i % 5 ? 1 : 2, FG);
  }
  {
    double f = n >= kly ? 1 : n / kly;
    int lx = cx + (int)((sx - cx) * f), ly2 = cy + (int)((sy - cy) * f);
    fw_line(cx, cy, lx, ly2, 2, HOT);
    fw_disc(lx, ly2, 4, HOT);
  }
  fw_disc(sx, sy, 5, 0xffe066);
  fw_text(sx - 3 * FW_CHAR_W / 2, sy + 10, "Sun", 0xffe066);
  fw_line(cx + R - 10 - (int)(scale * 5000), cy + R - 6, cx + R - 10, cy + R - 6, 1, DIM);
  fw_text(cx + R - 10 - (int)(scale * 5000), cy + R - 6 - FW_CHAR_H - 2, "5000 pc", DIM);

  /* the numbers on the right */
  x = cx + R + 40;
  y = top + 10;
  fw_text(x, y, "GRAVITY timed the star S2 round Sgr A*:", DIM); y += FW_CHAR_H + 6;
  fw_text(x, y, "R0 = 8178 parsecs, +-13 +-22", FG); y += 2 * FW_CHAR_H + 6;
  fw_text(x, y, "1 parsec = 648000/pi AU", FG); y += FW_CHAR_H + 4;
  fw_text(x, y, "1 AU = 149,597,870,700 m", FG); y += FW_CHAR_H + 4;
  fw_text(x, y, "1 light-year = 299,792,458 m/s x 365.25 days", FG); y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "so 1 parsec = %.4f light-years", lypc());
  fw_text(x, y, buf, FG); y += 2 * FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "8178 x %.4f = %.0f light-years", lypc(), ly);
  fw_text(x, y, buf, HOT); y += FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "(8143 to 8213 pc: %.0f to %.0f)", 8143 * lypc(), 8213 * lypc());
  fw_text(x, y, buf, DIM); y += 2 * FW_CHAR_H + 6;
  fw_text(x, y, "the ruler's marks are 1000 light-years apart:", DIM); y += FW_CHAR_H + 4;
  fw_text(x, y, "26 of them and two thirds of another", DIM); y += 2 * FW_CHAR_H + 6;
  if (n >= kly)
    snprintf(buf, sizeof buf, "after %.0f years the light from Sgr A* is here", ly);
  else
    snprintf(buf, sizeof buf, "%d,000 years after it left, %.0f to go", n, ly - n * 1000.0);
  if (n == 0) snprintf(buf, sizeof buf, "light leaving Sgr A*, %.0f years to go", ly);
  fw_text(x, y, buf, HOT); y += FW_CHAR_H + 4;
  fw_text(x, y, "what we see of the centre left it 26,673 years ago", DIM);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && n + step >= 0 && n + step <= MAXN) { n += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    n = atoi(argv[1]);
    if (n < 0 || n > MAXN) { fprintf(stderr, "usage: fact43x [N]   (N thousand years, 0 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact43x", "twentysix fact 43: the Sun and the galactic centre")) return 1;
  fw_run(draw, key);
  return 0;
}
