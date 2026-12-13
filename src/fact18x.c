/* fact18x.c - fact 18 of doc/facts.txt, in an X window.
 *
 *   There are 26 sporadic simple groups.
 *
 *   ./fact18x       the 26 groups as bars, one row each, the length of a
 *                   bar the number of digits of the group's order (log10
 *                   of it), grouped and coloured by generation: the 5
 *                   Mathieu groups, the 7 from the Leech lattice, the 8
 *                   more in the Monster, then the 6 pariahs. Lines on the
 *                   right join each of the 20 in the happy family to the
 *                   Monster that holds them; the pariahs stay outside.
 *
 * Orders from https://en.wikipedia.org/wiki/Sporadic_group (as products
 * of primes, see fact18.c). Escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define NP 18

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a };

/* bar and text colour of each generation; 0 = pariah */
static const unsigned BAR[4] = { 0x3a3f4a, 0x2f6b3f, 0x2f4f7f, 0x553f7a };
static const unsigned INK[4] = { 0xa0a8b8, 0x6fdc6f, 0x7fb4ff, 0xc0a0ff };
static const char *GEN[4] = {
  "pariahs: 6 not inside the Monster", "1st generation: the 5 Mathieu groups",
  "2nd generation: 7 from the Leech lattice", "3rd generation: 8 more in the Monster" };

static const unsigned prime[NP] = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31,
                                    37, 41, 43, 47, 59, 67, 71 };
static const struct { const char *sym, *name; int gen; unsigned char e[NP]; } G[] = {
  { "M11",  "Mathieu M11",   1, { 4, 2, 1, 0, 1 } },
  { "M12",  "Mathieu M12",   1, { 6, 3, 1, 0, 1 } },
  { "M22",  "Mathieu M22",   1, { 7, 2, 1, 1, 1 } },
  { "M23",  "Mathieu M23",   1, { 7, 2, 1, 1, 1, 0, 0, 0, 1 } },
  { "M24",  "Mathieu M24",   1, {10, 3, 1, 1, 1, 0, 0, 0, 1 } },
  { "J2",   "Janko J2",      2, { 7, 3, 2, 1 } },
  { "HS",   "Higman-Sims",   2, { 9, 2, 3, 1, 1 } },
  { "McL",  "McLaughlin",    2, { 7, 6, 3, 1, 1 } },
  { "Suz",  "Suzuki",        2, {13, 7, 2, 1, 1, 1 } },
  { "Co3",  "Conway Co3",    2, {10, 7, 3, 1, 1, 0, 0, 0, 1 } },
  { "Co2",  "Conway Co2",    2, {18, 6, 3, 1, 1, 0, 0, 0, 1 } },
  { "Co1",  "Conway Co1",    2, {21, 9, 4, 2, 1, 1, 0, 0, 1 } },
  { "He",   "Held",          3, {10, 3, 2, 3, 0, 0, 1 } },
  { "Fi22", "Fischer Fi22",  3, {17, 9, 2, 1, 1, 1 } },
  { "HN",   "Harada-Norton", 3, {14, 6, 6, 1, 1, 0, 0, 1 } },
  { "Th",   "Thompson",      3, {15,10, 3, 2, 0, 1, 0, 1, 0, 0, 1 } },
  { "Fi23", "Fischer Fi23",  3, {18,13, 2, 1, 1, 1, 1, 0, 1 } },
  { "Fi24'","Fischer Fi24'", 3, {21,16, 2, 3, 1, 1, 1, 0, 1, 1 } },
  { "B",    "Baby Monster",  3, {41,13, 6, 2, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1 } },
  { "M",    "Monster",       3, {46,20, 9, 6, 2, 3, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 0, 1 } },
  { "J1",   "Janko J1",      0, { 3, 1, 1, 1, 1, 0, 0, 1 } },
  { "J3",   "Janko J3",      0, { 7, 5, 1, 0, 0, 0, 1, 1 } },
  { "Ru",   "Rudvalis",      0, {14, 3, 3, 1, 0, 1, 0, 0, 0, 1 } },
  { "O'N",  "O'Nan",         0, { 9, 4, 1, 3, 1, 0, 0, 1, 0, 0, 1 } },
  { "Ly",   "Lyons",         0, { 8, 7, 6, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1 } },
  { "J4",   "Janko J4",      0, {21, 3, 1, 1, 3, 0, 0, 0, 1, 1, 1, 1, 0, 1 } },
};
#define NG (int)(sizeof G / sizeof G[0])

static double lg[NG];   /* log10 of each order */

static void draw(int w, int h)
{
  int rowy[NG], gen, i, k = 0, y, x0 = MARGIN, xn, xb, xe, xt, xd, rh, gap, top, bot;
  int mx = 0, my = 0;
  double slot;
  char buf[160];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 18: there are 26 sporadic simple groups", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4,
          "bar = digits in the group's order (log10)   lines: the 20 that live inside "
          "the Monster   escape/q: quit", DIM);

  top = MARGIN + 3 * (FW_CHAR_H + 4) + 8;
  bot = h - MARGIN - 2 * FW_CHAR_H - 10;
  slot = (bot - top) / (NG + 4 * 1.4);
  rh = (int)slot;
  if (rh < 4) rh = 4;
  gap = (int)(slot * 1.4);

  xn = x0 + 4 * FW_CHAR_W;               /* symbol */
  xb = xn + 21 * FW_CHAR_W;              /* bars start */
  xd = w - MARGIN - 60;                  /* dots for the happy family */
  xt = xd - 100;                         /* the Monster's end of the lines */
  xe = xt - 30;                          /* bars end at 54 digits */
  if (xe < xb + 60) xe = xb + 60;

  /* the digit scale */
  for (i = 0; i <= 50; i += 10) {
    int x = xb + (int)((xe - xb) * i / 54.0);
    fw_line(x, top - 4, x, bot, 1, GRID);
    snprintf(buf, sizeof buf, i ? "10^%d" : "1", i);
    fw_text(x - (int)strlen(buf) * FW_CHAR_W / 2, top - 4 - FW_CHAR_H, buf, DIM);
  }

  y = top;
  for (gen = 1; gen <= 4; gen++) {
    int g = gen % 4;
    y += gap - rh;
    fw_text(xn, y + (rh - FW_CHAR_H) / 2 - 2, GEN[g], INK[g]);
    y += rh;
    for (i = 0; i < NG; i++) {
      int len, bw, digits, hot;
      if (G[i].gen != g) continue;
      k++;
      hot = k == 26;
      rowy[i] = y + rh / 2;
      snprintf(buf, sizeof buf, "%2d", k);
      if (hot) fw_fill(x0 - 2, y + (rh - FW_CHAR_H) / 2 - 1, 2 * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
      fw_text(x0, y + (rh - FW_CHAR_H) / 2, buf, hot ? DARK : DIM);
      fw_text(xn, y + (rh - FW_CHAR_H) / 2, G[i].sym, INK[g]);
      fw_text(xn + 6 * FW_CHAR_W, y + (rh - FW_CHAR_H) / 2, G[i].name, FG);
      digits = (int)lg[i] + 1;
      bw = (int)((xe - xb) * lg[i] / 54.0);
      fw_fill(xb, y + (rh > 6), bw, rh - 2 * (rh > 6), BAR[g]);
      snprintf(buf, sizeof buf, "%d", digits);
      len = (int)strlen(buf) * FW_CHAR_W;
      if (bw > len + 8)
        fw_text(xb + bw - len - 4, y + (rh - FW_CHAR_H) / 2, buf, INK[g]);
      if (!strcmp(G[i].sym, "M")) { mx = xb + bw; my = y + rh / 2; }
      y += rh;
    }
  }
  fw_text(xe - 10 * FW_CHAR_W, bot + 4, "digits in the order", DIM);

  /* lines from each member of the happy family to the Monster */
  for (i = 0; i < NG; i++) {
    int x = xd;
    if (!G[i].gen) {
      fw_line(x - 4, rowy[i] - 4, x + 4, rowy[i] + 4, 1, DIM);
      fw_line(x - 4, rowy[i] + 4, x + 4, rowy[i] - 4, 1, DIM);
      continue;
    }
    if (!strcmp(G[i].sym, "M")) continue;
    fw_line(xt, my, x, rowy[i], 1, BAR[G[i].gen]);
    fw_disc(x, rowy[i], 3, INK[G[i].gen]);
  }
  fw_line(mx + 2, my, xt, my, 2, INK[3]);
  fw_disc(xt, my, 5, INK[3]);
  for (i = 0; i < NG && G[i].gen; i++) ;
  fw_text(xd + 9, rowy[i] - FW_CHAR_H / 2, "outside", DIM);
  fw_text(xd + 9, rowy[0] - FW_CHAR_H / 2, "inside M", INK[3]);

  /* the count */
  y = h - MARGIN - FW_CHAR_H;
  x0 = MARGIN;
  for (gen = 1; gen <= 4; gen++) {
    static const char *n[4] = { "6 pariahs", "5", "7", "8" };
    snprintf(buf, sizeof buf, "%s%s", n[gen % 4], gen < 4 ? " + " : " = ");
    fw_text(x0, y, buf, INK[gen % 4]);
    x0 += (int)strlen(buf) * FW_CHAR_W;
    if (gen == 3) {
      fw_text(x0, y, "(20 in the happy family) + ", DIM);
      x0 += 27 * FW_CHAR_W;
    }
  }
  fw_fill(x0 - 3, y - 2, 2 * FW_CHAR_W + 6, FW_CHAR_H + 4, HOT);
  fw_text(x0, y, "26", DARK);
  fw_text(x0 + 4 * FW_CHAR_W, y, "sporadic groups   (the Tits group, sometimes a 27th, is "
          "not counted)", DIM);
}

static int key(int k)
{
  return k == FW_ESCAPE || k == FW_Q ? -1 : 0;
}

int main(int argc, char **argv)
{
  int i, j;
  (void)argv;
  if (argc > 1) {
    fputs("usage: fact18x\n", stderr);
    return 2;
  }
  for (i = 0; i < NG; i++)
    for (j = 0; j < NP; j++) lg[i] += G[i].e[j] * log10((double)prime[j]);
  if (fw_open("twentysix fact 18: the 26 sporadic groups", 1000, 640)) {
    fputs("fact18x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
