/* fact39x.c - fact 39 of doc/facts.txt, in an X window.
 *
 *   There are exactly two groups of order 26: the cyclic group Z26 and
 *   the dihedral group D13.
 *
 *   ./fact39x       both groups side by side as two rings of 13: the
 *                   outer ring is a^0 ... a^12, the inner ring the same
 *                   times b, the spokes are b and the ring arrows are a.
 *                   In Z26 the inner ring turns the same way as the outer
 *                   (ba = ab); in D13 it turns the other way (ba = a^-1 b).
 *                   Those are the only two choices, as b a b = a^k needs
 *                   k^2 = 1 (mod 13), so k = 1 or 12
 *   ./fact39x P     the same for order 2P, P = 3, 5, 7, 11 or 13
 *
 * Left and right (or - and +) step P; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "factx.h"

static const int PS[5] = { 3, 5, 7, 11, 13 };
static int pi_ = 4;

static void arrow(int x0, int y0, int x1, int y1, unsigned c)
{
  double dx = x1 - x0, dy = y1 - y0, l = sqrt(dx * dx + dy * dy);
  int hx, hy, p[6];
  fw_line(x0, y0, x1, y1, 2, c);
  if (l < 1) return;
  hx = x1 - (int)(18 * dx / l); hy = y1 - (int)(18 * dy / l);
  p[0] = x1 - (int)(10 * dx / l); p[1] = y1 - (int)(10 * dy / l);
  p[2] = hx - (int)(5 * dy / l); p[3] = hy + (int)(5 * dx / l);
  p[4] = hx + (int)(5 * dy / l); p[5] = hy - (int)(5 * dx / l);
  fw_poly(p, 3, c);
}

/* the Cayley graph: outer ring a^i, inner ring a^i b; the arrow from
 * a^i b goes to a^i b a = a^(i + k) b */
static void group(int cx, int cy, int R, int p, int k, const char *name)
{
  int i, ox[16], oy[16], ix[16], iy[16];
  char buf[64];
  for (i = 0; i < p; i++) {
    double t = 2 * PI * i / p - PI / 2;
    ox[i] = cx + (int)(R * cos(t)); oy[i] = cy + (int)(R * sin(t));
    ix[i] = cx + (int)(R * 0.55 * cos(t)); iy[i] = cy + (int)(R * 0.55 * sin(t));
  }
  for (i = 0; i < p; i++) {
    fw_line(ox[i], oy[i], ix[i], iy[i], 1, DIM);
    arrow(ox[i], oy[i], ox[(i + 1) % p], oy[(i + 1) % p], BLUEFG);
    arrow(ix[i], iy[i], ix[(i + k) % p], iy[(i + k) % p], k == 1 ? BLUEFG : HOT);
  }
  for (i = 0; i < p; i++) {
    fw_disc(ox[i], oy[i], 5, FG);
    fw_disc(ix[i], iy[i], 5, k == 1 ? FG : HOT);
  }
  fx_ctext(cx - R, cy + R + 16, 2 * R, name, FG);
  snprintf(buf, sizeof buf, "b a b = a^%d", k == 1 ? 1 : -1);
  fx_ctext(cx - R, cy + R + 16 + FW_CHAR_H + 4, 2 * R, buf, k == 1 ? BLUEFG : HOT);
}

static void draw(int w, int h)
{
  int p = PS[pi_], top, R, y, k, len;
  char buf[200];

  if (p == 13) snprintf(buf, sizeof buf, "fact 39: there are exactly two groups of order 26, Z26 and D13");
  else snprintf(buf, sizeof buf, "the two groups of order %d = 2 x %d: Z%d and D%d", 2 * p, p, 2 * p, p);
  top = fx_head(w, h, buf, "rings: a^i outside, a^i b inside; spokes: b; arrows: times a   "
                "left/right: another odd prime   escape or q: quit");
  R = (h - top - 7 * FW_CHAR_H - 40) / 2;
  if (R > w / 5) R = w / 5;
  snprintf(buf, sizeof buf, "Z%d, cyclic: the inner ring turns with the outer", 2 * p);
  group(MARGIN + R + 20, top + R + 10, R, p, 1, buf);
  snprintf(buf, sizeof buf, "D%d, dihedral: the inner ring turns against it", p);
  group(w - MARGIN - R - 20, top + R + 10, R, p, p - 1, buf);
  y = h - MARGIN - 3 * (FW_CHAR_H + 6);
  snprintf(buf, sizeof buf, "b a b = a^k with b^2 = 1 needs k^2 = 1 (mod %d):", p);
  fw_text(MARGIN, y, buf, DIM);
  y += FW_CHAR_H + 6;
  len = 0;
  for (k = 1; k < p; k++)
    len += snprintf(buf + len, sizeof buf - len, "%s%d^2=%d", k > 1 ? "  " : "", k, k * k % p);
  fw_text(MARGIN, y, buf, FG);
  y += FW_CHAR_H + 6;
  snprintf(buf, sizeof buf, "only k = 1 and k = %d: two groups", p - 1);
  fw_text(MARGIN, y, buf, HOT);
}

static int key(int k)
{
  int step, r = fx_key(k, &step);
  if (step && pi_ + step >= 0 && pi_ + step < 5) { pi_ += step; return 1; }
  return r < 0 ? -1 : 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    int p = atoi(argv[1]);
    for (pi_ = 0; pi_ < 5 && PS[pi_] != p; pi_++) ;
    if (pi_ == 5) { fprintf(stderr, "usage: fact39x [P]   (P = 3, 5, 7, 11 or 13)\n"); return 2; }
  }
  if (fx_open("fact39x", "twentysix fact 39: the groups of order 26")) return 1;
  fw_run(draw, key);
  return 0;
}
