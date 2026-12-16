/* fact31x.c - fact 31 of doc/facts.txt, in an X window.
 *
 *   Put 1 to 12 on the 12 points of a six-pointed star so that every
 *   line of four has the same sum: that sum is 26.
 *
 *   ./fact31x       the star with one of the 80 arrangements, each line
 *                   in its own colour with its sum, and beside it the
 *                   reason: 6 lines x 26 = 156 = 2 x (1 + ... + 12)
 *   ./fact31x N     start at arrangement N (1 to 80)
 *
 * Left and right (or - and +) step through the 80 arrangements (turns
 * and mirror images of the star count as the same); escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"
#include "hexagram.h"

#define MARGIN 16
#define PI 3.14159265358979323846

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a };
static const unsigned LC[6] = { 0x7fb4ff, 0x8fd18f, 0xe5a0ff, 0xffb347, 0xff6b6b, 0x6fdcdc };

static int pick[80], np, cur;

static void draw(int w, int h)
{
  const int *s = hex_sol[pick[cur]];
  int top = MARGIN + 3 * (FW_CHAR_H + 4), R, cx, cy, px[12], py[12], i, l, k, x, y;
  char buf[160];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 31: 1 to 12 on a six-pointed star, every line of four with "
          "the same sum: the sum is 26", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: another of the 80 arrangements   "
          "escape or q: quit", DIM);

  R = (h - top - MARGIN) * 9 / 20 - 4;   /* leaves room for the circles, R / 9 */
  if (R > (w * 55 / 100) / 2 - 20) R = (w * 55 / 100) / 2 - 20;
  if (R < 40) R = 40;
  cx = MARGIN + R + 20;
  cy = top + R + R / 9 + 4;
  for (i = 0; i < 6; i++) {
    double a = (90 + 60 * i) * PI / 180, b = (120 + 60 * i) * PI / 180;
    px[i] = cx + (int)lround(R * cos(a));  py[i] = cy - (int)lround(R * sin(a));
    px[6 + i] = cx + (int)lround(R / sqrt(3) * cos(b));
    py[6 + i] = cy - (int)lround(R / sqrt(3) * sin(b));
  }
  for (l = 0; l < 6; l++)
    fw_line(px[LINES[l][0]], py[LINES[l][0]], px[LINES[l][3]], py[LINES[l][3]], 3, LC[l]);
  for (i = 0; i < 12; i++) {
    int r = R / 9 < 12 ? 12 : R / 9;
    fw_disc(px[i], py[i], r, BG);
    fw_circle(px[i], py[i], r, 2, FG);
    snprintf(buf, sizeof buf, "%d", s[i]);
    fw_text(px[i] - fw_textw(buf) / 2, py[i] - FW_CHAR_H / 2, buf, FG);
  }

  /* the lines and the reason */
  x = cx + R + 50;
  y = top + 10;
  snprintf(buf, sizeof buf, "arrangement %d of 80", cur + 1);
  fw_text(x, y, buf, DIM);
  y += 2 * FW_CHAR_H;
  for (l = 0; l < 6; l++, y += FW_CHAR_H + 8) {
    int sum = 0, len = 0;
    for (k = 0; k < 4; k++) {
      len += snprintf(buf + len, sizeof buf - len, k ? " + %2d" : "%2d", s[LINES[l][k]]);
      sum += s[LINES[l][k]];
    }
    snprintf(buf + len, sizeof buf - len, " = %d", sum);
    fw_fill(x, y + 3, 14, 6, LC[l]);
    fw_text(x + 22, y, buf, FG);
  }
  y += FW_CHAR_H;
  fw_text(x, y, "every number is on two lines, so", DIM); y += FW_CHAR_H + 6;
  fw_text(x, y, "6 line sums = 2 x (1 + 2 + ... + 12)", FG); y += FW_CHAR_H + 6;
  fw_text(x, y, "            = 2 x 78 = 156", FG); y += FW_CHAR_H + 6;
  fw_text(x, y, "one line    = 156 / 6 = 26", HOT); y += 2 * FW_CHAR_H + 6;
  fw_text(x, y, "960 arrangements, 80 up to turning", DIM); y += FW_CHAR_H + 6;
  fw_text(x, y, "and mirroring the star", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (cur + 1 < np) { cur++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (cur > 0) { cur--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  int i;

  hex_search(0, 26);
  for (i = 0; i < hex_n && i < 1000; i++)
    if (hex_first(hex_sol[i]) && np < 80) pick[np++] = i;
  if (argc > 1) {
    cur = atoi(argv[1]) - 1;
    if (cur < 0 || cur >= np) {
      fprintf(stderr, "usage: fact31x [N]   (N from 1 to %d)\n", np);
      return 2;
    }
  }
  if (fw_open("twentysix fact 31: the magic hexagram", FW_W, FW_H)) {
    fputs("fact31x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
