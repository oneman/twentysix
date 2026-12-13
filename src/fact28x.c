/* fact28x.c - fact 28 of doc/facts.txt, in an X window.
 *
 *   The largest difference between two of Earth's time zones is 26
 *   hours, from UTC-12 to UTC+14.
 *
 *   ./fact28x       a band of the whole-hour offsets from UTC-12 to
 *                   UTC+14, 26 hours from end to end, each showing its
 *                   clock and its date when it is 10:00 UTC: the day
 *                   before (blue), the UTC date (grey) or the day after
 *                   (green). Under it each offset's dates against UTC time,
 *                   a staircase 26 hours from end to end, with a line at
 *                   the hour shown: it crosses three dates from 10:00 to
 *                   11:59 UTC, and date D is in use somewhere for 50 hours.
 *   ./fact28x H     start at H:00 UTC (0 to 23)
 *
 * Left and right (or - and +) step the UTC hour; escape or q quits.
 * Source: https://en.wikipedia.org/wiki/26_(number); the two ends are as
 * given in doc/facts.txt.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)
#define WEST -12
#define EAST 14
#define NZ (EAST - WEST + 1)

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36, CELLFG = 0xaab2c0 };

static int hr = 10;

/* the date at offset off at hour h UTC: -1 the day before, 0, 1 the day after */
static int date(int h, int off) { int m = h + off; return m < 0 ? -1 : m >= 24 ? 1 : 0; }

static int dates(int h)
{
  int seen[3] = { 0, 0, 0 }, off;
  for (off = WEST; off <= EAST; off++) seen[date(h, off) + 1] = 1;
  return seen[0] + seen[1] + seen[2];
}

static void centre(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = (int)strlen(s) * FW_CHAR_W;
  if (tw <= w) fw_text(x + (w - tw) / 2, y, s, rgb);
}

/* the UTC hours from A to B round day D, for the chart of dates */
#define A -16
#define B 40

static void draw(int w, int h)
{
  static const unsigned fill[3] = { BLUE, CELL, GREEN }, ink[3] = { BLUEFG, CELLFG, GREENFG };
  static const char *dname[3] = { "D-1", "D", "D+1" };
  int cw = (w - 2 * MARGIN) / NZ, x0, y, off, k, ch, x, tw, rh, ax, aw, three = dates(hr) == 3;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 28: the largest difference between two of Earth's time zones "
          "is 26 hours, from UTC-12 to UTC+14", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: an hour earlier or later (UTC)   "
          "escape: quit", DIM);
  x0 = MARGIN + (w - 2 * MARGIN - NZ * cw) / 2;

  /* the 26 hours from end to end */
  y = MARGIN + 3 * LINE;
  fw_line(x0 + cw / 2, y + 8, x0 + (NZ - 1) * cw + cw / 2, y + 8, 2, HOT);
  fw_line(x0 + cw / 2, y + 2, x0 + cw / 2, y + 14, 2, HOT);
  fw_line(x0 + (NZ - 1) * cw + cw / 2, y + 2, x0 + (NZ - 1) * cw + cw / 2, y + 14, 2, HOT);
  snprintf(buf, sizeof buf, "UTC-12 to UTC+14: 14 - (-12) = 26 hours");
  tw = (int)strlen(buf) * FW_CHAR_W;
  fw_fill(x0 + (NZ * cw - tw) / 2 - 6, y, tw + 12, 16, BG);
  fw_text(x0 + (NZ * cw - tw) / 2, y + 2, buf, HOT);

  /* the band of offsets, each with its clock and date at hr:00 UTC */
  y += 22;
  ch = 2 * FW_CHAR_H + 16;
  for (off = WEST, k = 0; off <= EAST; off++, k++) {
    int d = date(hr, off), lt = ((hr + off) % 24 + 24) % 24;
    x = x0 + k * cw;
    snprintf(buf, sizeof buf, "%+d", off);
    centre(x, y, cw, off ? buf : "0", off == WEST || off == EAST ? HOT : FG);
    fw_fill(x + 1, y + LINE, cw - 2, ch, fill[d + 1]);
    if (off == WEST || off == EAST) fw_frame(x + 1, y + LINE, cw - 2, ch, 2, HOT);
    snprintf(buf, sizeof buf, "%02d:00", lt);
    if ((int)strlen(buf) * FW_CHAR_W > cw - 4) buf[2] = 0;
    centre(x, y + LINE + 5, cw, buf, FG);
    centre(x, y + LINE + ch - FW_CHAR_H - 4, cw, dname[d + 1], ink[d + 1]);
  }
  y += LINE + ch + 8;
  x = x0;
  for (k = 0; k < 3; k++) {
    static const char *long_name[3] = { "D-1 the day before the UTC date", "D the UTC date",
                                        "D+1 the day after" };
    fw_fill(x, y + 1, 10, 10, fill[k]);
    fw_text(x + 14, y, long_name[k], ink[k]);
    x += ((int)strlen(long_name[k]) + 5) * FW_CHAR_W;
  }
  y += LINE + 4;
  snprintf(buf, sizeof buf, "at %02d:00 UTC %d dates are in use%s", hr, dates(hr),
           three ? ": it is already tomorrow at UTC+14 and still yesterday at UTC-12" : "");
  fw_text(x0, y, buf, three ? HOT : FG);

  /* the dates at each offset along the UTC clock, hours A to B of day D */
  y += LINE + 10;
  fw_text(x0, y, "each offset's date against UTC time, the line at the hour shown; date D "
          "is in use somewhere for 24 + 26 = 50 hours (framed)", DIM);
  y += LINE + 2;
  ax = x0 + 8 * FW_CHAR_W;
  aw = NZ * cw - 8 * FW_CHAR_W;
  rh = (h - y - 3 * LINE - 8) / NZ;
  if (rh > 12) rh = 12;
  if (rh < 2) rh = 2;
  for (off = EAST, k = 0; off >= WEST; off--, k++) {
    int ry = y + k * rh, t0 = -off, t1 = 24 - off;      /* date D there, in UTC hours */
    int xa = ax + (t0 - A) * aw / (B - A), xb = ax + (t1 - A) * aw / (B - A);
    fw_fill(ax, ry, xa - ax, rh - 1, BLUE);
    fw_fill(xa, ry, xb - xa, rh - 1, CELL);
    fw_fill(xb, ry, ax + aw - xb, rh - 1, GREEN);
    if (off == EAST || off == WEST || off == 0) {
      snprintf(buf, sizeof buf, "UTC%+d", off);
      if (rh >= FW_CHAR_H - 4)
        fw_text(x0, ry + (rh - FW_CHAR_H) / 2, off ? buf : "UTC", off ? HOT : FG);
    }
  }
  /* hours of the axis, the 50 hours of date D, and now */
  for (k = A; k <= B; k += 6) {
    x = ax + (k - A) * aw / (B - A);
    fw_fill(x, y + NZ * rh, 1, 4, DIM);
    snprintf(buf, sizeof buf, "%02d:00 %s", (k % 24 + 24) % 24, k < 0 ? "D-1" : k >= 24 ? "D+1" : "D");
    centre(x - 40, y + NZ * rh + 6, 80, buf, DIM);
  }
  {
    int xa = ax + (-EAST - A) * aw / (B - A), xb = ax + (24 - WEST - A) * aw / (B - A);
    fw_frame(xa, y - 1, xb - xa, NZ * rh + 1, 1, DIM);
    x = ax + (hr - A) * aw / (B - A);
    fw_fill(x - 1, y - 6, 3, NZ * rh + 10, three ? HOT : FG);
    snprintf(buf, sizeof buf, "%02d:00 UTC", hr);
    fw_text(x + 6, y + NZ * rh + 6 + LINE, buf, three ? HOT : FG);
  }
}

static int key(int c)
{
  switch (c) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS: hr = (hr + 1) % 24; return 1;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS: hr = (hr + 23) % 24; return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 0 || a > 23) {
      fputs("usage: fact28x [H]   (H a UTC hour from 0 to 23)\n", stderr);
      return 2;
    }
    hr = a;
  }
  if (fw_open("twentysix fact 28: time zones 26 hours apart", 1000, 640)) {
    fputs("fact28x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
