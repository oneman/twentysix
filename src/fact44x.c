/* fact44x.c - fact 44 of doc/facts.txt, in an X window.
 *
 *   Earth-Mars launch windows come round about every 26 months.
 *
 *   ./fact44x       the orbits of Earth and Mars from above (circles, to
 *                   scale) at the launch window of late 2024: Mars 44
 *                   degrees ahead of Earth, and the half ellipse a craft
 *                   flies in 259 days to meet it; beside it 26 cells for
 *                   the months from one window to the next and the windows
 *                   on a time line
 *   ./fact44x N     the Nth window after that one (0 to 400)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "factwin.h"
#include "factx.h"

#define EARTH 365.256363
#define MARS 686.980
#define AMARS 1.523679
#define OPP 2460692.0                /* opposition of 16 January 2025 */
#define MAXN 400

static int n = 0;

static double synodic(void) { return 1 / (1 / EARTH - 1 / MARS); }
static double flight(void) { return EARTH * pow((1 + AMARS) / 2, 1.5) / 2; }
static double lead(void) { return 180 - 360 * flight() / MARS; }

/* Earth's mean longitude in radians, from J2000 */
static double learth(double jd) { return (100.464 + 360 / EARTH * (jd - 2451545)) * PI / 180; }

static void date(double jd, int *y, int *m, int *d)
{
  long z = (long)(jd + 0.5), a, b, c, dd, e, alpha;
  alpha = (long)((z - 1867216.25) / 36524.25);
  a = z + 1 + alpha - alpha / 4;
  b = a + 1524;
  c = (long)((b - 122.1) / 365.25);
  dd = (long)(365.25 * c);
  e = (long)((b - dd) / 30.6001);
  *d = (int)(b - dd - (long)(30.6001 * e));
  *m = (int)(e < 14 ? e - 1 : e - 13);
  *y = (int)(*m > 2 ? c - 4716 : c - 4715);
}

static const char *mon[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep",
                             "Oct", "Nov", "Dec" };

static void datestr(char *buf, size_t sz, double jd)
{
  int y, m, d;
  date(jd, &y, &m, &d);
  snprintf(buf, sz, "%d %s %d", d, mon[m - 1], y);
}

static void planet(int cx, int cy, double sc, double r, double ang, int rad, unsigned c)
{
  fw_disc(cx + (int)(sc * r * cos(ang)), cy - (int)(sc * r * sin(ang)), rad, c);
}

static void draw(int w, int h)
{
  double s = synodic(), opp = OPP + n * s, launch = opp - lead() / 360 * s, arrive = launch + flight();
  double le = learth(launch), lm = le + lead() * PI / 180, sc, a = (1 + AMARS) / 2,
         e = (AMARS - 1) / (AMARS + 1), t;
  int top, cx, cy, R, i, px = 0, py = 0, x, y, u, k;
  char buf[160], b1[40], b2[40], b3[40];

  top = fx_head(w, h, "fact 44: Earth-Mars launch windows come round about every 26 months",
                "left / right: the next or last window; escape or q: quit");

  R = (h - top - MARGIN - 2 * FW_CHAR_H) / 2;
  cx = MARGIN + R + 10;
  cy = top + R;
  sc = R / 1.6;
  fw_circle(cx, cy, (int)(sc * 1.0), 1, BLUE);
  fw_circle(cx, cy, (int)(sc * AMARS), 1, 0x7f3f2f);
  fw_disc(cx, cy, 8, 0xffe066);
  /* the transfer: perihelion at Earth, aphelion at Mars's orbit */
  for (i = 0; i <= 180; i++) {
    double th = i * PI / 180, r = a * (1 - e * e) / (1 + e * cos(th));
    x = cx + (int)(sc * r * cos(le + th));
    y = cy - (int)(sc * r * sin(le + th));
    if (i) fw_line(px, py, x, y, 2, HOT);
    px = x; py = y;
  }
  /* Mars's path during the flight */
  for (t = 0, i = 0; t <= flight(); t += 2, i++) {
    double ang = lm + 2 * PI * t / MARS;
    x = cx + (int)(sc * AMARS * cos(ang));
    y = cy - (int)(sc * AMARS * sin(ang));
    if (i) fw_line(px, py, x, y, 2, RED);
    px = x; py = y;
  }
  fw_line(cx, cy, cx + (int)(sc * 1.0 * cos(le)), cy - (int)(sc * 1.0 * sin(le)), 1, DIM);
  fw_line(cx, cy, cx + (int)(sc * AMARS * cos(lm)), cy - (int)(sc * AMARS * sin(lm)), 1, DIM);
  planet(cx, cy, sc, 1.0, le, 6, BLUEFG);
  planet(cx, cy, sc, AMARS, lm, 5, RED);
  planet(cx, cy, sc, 1.0, learth(arrive), 4, DIM);
  planet(cx, cy, sc, AMARS, le + PI, 5, RED);
  snprintf(buf, sizeof buf, "%.1f", lead());
  fw_text(cx + (int)(40 * cos(le + lead() * PI / 360)) - 12, cy - (int)(40 * sin(le + lead() * PI / 360)) - 6,
          buf, FG);
  x = cx + (int)(sc * 1.0 * cos(le)); y = cy - (int)(sc * 1.0 * sin(le));
  fw_text(x + 10, y - 4, "Earth", BLUEFG);
  x = cx + (int)(sc * AMARS * cos(lm)); y = cy - (int)(sc * AMARS * sin(lm));
  fw_text(x + 10, y - 4, "Mars", RED);

  /* the numbers */
  x = cx + R + 40;
  y = top;
  datestr(b1, sizeof b1, launch);
  datestr(b2, sizeof b2, arrive);
  datestr(b3, sizeof b3, opp);
  snprintf(buf, sizeof buf, "window %d: leave about %s,", n, b1);
  fw_text(x, y, buf, HOT); y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "arrive %s, %.0f days later", b2, flight());
  fw_text(x, y, buf, HOT); y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "Mars opposite the Sun %s", b3);
  fw_text(x, y, buf, DIM); y += FW_CHAR_H + 4;
  fw_text(x, y, "(circular orbits; the real dates differ by weeks)", DIM); y += 2 * FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "leave when Mars is 180 - 360 x %.0f / %.0f = %.1f", flight(), MARS, lead());
  fw_text(x, y, buf, FG); y += FW_CHAR_H + 4;
  fw_text(x, y, "degrees ahead; Earth gains a lap on Mars every", FG); y += FW_CHAR_H + 4;
  snprintf(buf, sizeof buf, "1 / (1/%.2f - 1/%.2f) = %.1f days = %.2f months", EARTH, MARS, s, s / (365.2425 / 12));
  fw_text(x, y, buf, FG); y += 2 * FW_CHAR_H + 6;

  /* 26 month cells, the last one filled 62% */
  u = (w - MARGIN - x) / 26;
  if (u > 18) u = 18;
  for (k = 0; k < 26; k++) {
    double f = s / (365.2425 / 12) - k;
    fw_frame(x + k * u + 1, y, u - 2, u - 2, 1, DIM);
    if (f > 0) fw_fill(x + k * u + 1, y, (int)((u - 2) * (f > 1 ? 1 : f)), u - 2, HOT);
  }
  y += u + 6;
  fw_text(x, y, "the months from one window to the next", DIM); y += 2 * FW_CHAR_H + 10;

  /* a time line of the windows around this one */
  {
    int lw = w - MARGIN - x - 2 * FW_CHAR_W, y0 = y + FW_CHAR_H + 6, yr, base;
    date(launch, &base, &i, &k);
    base -= 4;
    fw_line(x, y0, x + lw, y0, 1, DIM);
    for (yr = 0; yr <= 16; yr += 2) {
      int tx = x + lw * yr / 16;
      fw_line(tx, y0 - 3, tx, y0 + 3, 1, DIM);
      snprintf(buf, sizeof buf, "%d", base + yr);
      fw_text(tx - fw_textw(buf) / 2, y0 + 8, buf, DIM);
    }
    for (k = n - 4; k <= n + 4; k++) {
      double l = OPP + k * s - lead() / 360 * s, yrs;
      int yy, mm, dd;
      if (k < 0) continue;
      date(l, &yy, &mm, &dd);
      yrs = yy + (mm - 1) / 12.0 + dd / 365.0 - base;
      if (yrs < 0 || yrs > 16) continue;
      fw_disc(x + (int)(lw * yrs / 16), y0, k == n ? 6 : 4, k == n ? HOT : BLUEFG);
    }
    fw_text(x, y0 + 2 * FW_CHAR_H + 6, "the windows, one each 26 months or so", DIM);
  }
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
    if (n < 0 || n > MAXN) { fprintf(stderr, "usage: fact44x [N]   (window N, 0 to %d)\n", MAXN); return 2; }
  }
  if (fx_open("fact44x", "twentysix fact 44: Mars launch windows")) return 1;
  fw_run(draw, key);
  return 0;
}
