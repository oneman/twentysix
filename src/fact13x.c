/* fact13x.c - fact 13 of doc/facts.txt, in an X window.
 *
 *   26 is the 5th telephone number: there are 26 ways to connect 5
 *   people by phone calls in pairs, some left out.
 *
 *   ./fact13x       all 26 ways as small diagrams: 5 people A..E round a
 *                   circle and a line for each call, grouped by the
 *                   number of calls, 1 + 10 + 15 = 26; under them the
 *                   telephone numbers 1, 1, 2, 4, 10, 26, 76, 232
 *   ./fact13x N     the same for N people (1 to 7)
 *
 * Left and right (or - and +) step N; escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)
#define MAXN 7
#define MAXWAYS 232

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36, BOX = 0x1e2127 };

static int n = 5, nways, mate[MAXN];
static signed char way[MAXWAYS][MAXN];   /* who each person calls, or themself */
static int calls[MAXWAYS];

/* every way, the same order as fact13: the first free person calls each
 * later free person in turn, or stays off the phone */
static void ways(int i)
{
  int j, k;
  if (i == n) {
    calls[nways] = 0;
    for (k = 0; k < n; k++) { way[nways][k] = mate[k]; calls[nways] += mate[k] > k; }
    nways++;
    return;
  }
  if (mate[i] >= 0) { ways(i + 1); return; }
  for (j = i + 1; j < n; j++)
    if (mate[j] < 0) {
      mate[i] = j; mate[j] = i;
      ways(i + 1);
      mate[j] = -1;
    }
  mate[i] = i;
  ways(i + 1);
  mate[i] = -1;
}

static void make(void)
{
  memset(mate, -1, sizeof mate);
  nways = 0;
  ways(0);
}

static long tel(int m)
{
  long a = 1, b = 1, c;
  int i;
  for (i = 2; i <= m; i++) { c = b + (i - 1) * a; a = b; b = c; }
  return b;
}

/* one diagram in a box of side c */
static void diagram(int x, int y, int c, int k, int num)
{
  int px[MAXN], py[MAXN], i, r = c * 32 / 100, dot = c / 14 + 1;
  double pi = acos(-1);
  char buf[16];

  fw_fill(x + 2, y + 2, c - 4, c - 4, BOX);
  for (i = 0; i < n; i++) {
    double a = pi / 2 - 2 * pi * i / n;
    px[i] = x + c / 2 + (int)lround(r * cos(a));
    py[i] = y + c / 2 + 4 - (int)lround(r * sin(a));
    if (n == 1) py[i] = y + c / 2;
  }
  for (i = 0; i < n; i++)
    if (way[k][i] > i)
      fw_line(px[i], py[i], px[(int)way[k][i]], py[(int)way[k][i]], c >= 60 ? 3 : 2, BLUEFG);
  for (i = 0; i < n; i++) {
    int on = way[k][i] != i;
    fw_disc(px[i], py[i], dot, on ? BLUEFG : DIM);
    if (c >= 70) {
      double a = pi / 2 - 2 * pi * i / n;
      buf[0] = 'A' + i; buf[1] = 0;
      fw_text(px[i] + (int)lround((dot + 7) * cos(a)) - FW_CHAR_W / 2,
              py[i] - (int)lround((dot + 7) * sin(a)) - FW_CHAR_H / 2, buf, on ? FG : DIM);
    }
  }
  if (c >= 40) {
    snprintf(buf, sizeof buf, "%d", num);
    fw_text(x + 5, y + 4, buf, num == 26 && n == 5 ? HOT : DIM);
  }
}

static void draw(int w, int h)
{
  static const char *word[] = { "no calls", "one call", "two calls", "three calls" };
  int count[MAXN / 2 + 1] = { 0 }, ng = n / 2 + 1, c, per = 1, rows, k, g, x, y, i, num;
  int top = MARGIN + 3 * LINE, bottom = 3 * LINE + 8;
  char buf[200];

  for (k = 0; k < nways; k++) count[calls[k]]++;
  /* the biggest boxes that fit */
  for (c = 130; c > 12; c--) {
    per = (w - 2 * MARGIN) / c;
    if (per < 1) continue;
    for (rows = 0, g = 0; g < ng; g++) rows += (count[g] + per - 1) / per;
    if (rows * c + ng * (LINE + 4) <= h - top - bottom) break;
  }

  fw_fill(0, 0, w, h, BG);
  if (n == 5)
    snprintf(buf, sizeof buf, "fact 13: 26 is the 5th telephone number: there are 26 ways to "
             "connect 5 people by phone calls in pairs");
  else
    snprintf(buf, sizeof buf, "%d ways to connect %d %s by phone calls in pairs", nways, n,
             n == 1 ? "person" : "people");
  fw_text(MARGIN, MARGIN, buf, FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: fewer or more people   escape: quit", DIM);

  y = top;
  num = 0;
  for (g = 0; g < ng; g++) {
    snprintf(buf, sizeof buf, "%s: %d", g < 4 ? word[g] : "calls", count[g]);
    fw_text(MARGIN, y, buf, GREENFG);
    y += LINE + 4;
    for (k = 0, i = 0; k < nways; k++) {
      if (calls[k] != g) continue;
      x = MARGIN + (i % per) * c;
      diagram(x, y + (i / per) * c, c, k, ++num);
      i++;
    }
    y += (count[g] + per - 1) / per * c;
  }

  /* the sum and the sequence */
  y = h - bottom + 4;
  x = MARGIN;
  for (g = 0; g < ng; g++) {
    snprintf(buf, sizeof buf, "%d %s ", count[g], g + 1 < ng ? "+" : "=");
    fw_text(x, y, buf, FG);
    x += (int)strlen(buf) * FW_CHAR_W;
  }
  snprintf(buf, sizeof buf, "%d", nways);
  fw_fill(x - 2, y - 1, (int)strlen(buf) * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
  fw_text(x, y, buf, DARK);
  x += ((int)strlen(buf) + 1) * FW_CHAR_W;
  fw_text(x, y, n == 5 ? "ways for 5 people" : "ways", FG);
  y += LINE;
  fw_text(MARGIN, y, "T(n) = T(n-1) + (n-1) T(n-2), the last person off the phone or "
          "calling one of the others:", DIM);
  y += LINE;
  x = MARGIN;
  for (k = 0; k <= 8; k++) {
    int cur = k == n;
    snprintf(buf, sizeof buf, "T(%d) = %ld", k, tel(k));
    if (cur) fw_fill(x - 2, y - 1, (int)strlen(buf) * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x, y, buf, cur ? DARK : k == 5 ? HOT : BLUEFG);
    x += ((int)strlen(buf) + 3) * FW_CHAR_W;
  }
}

static int key(int c)
{
  switch (c) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n < MAXN) { n++; make(); return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n > 1) { n--; make(); return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long a = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || a < 1 || a > MAXN) {
      fprintf(stderr, "usage: fact13x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  make();
  if (fw_open("twentysix fact 13: 26 ways to connect 5 people by phone", 1000, 640)) {
    fputs("fact13x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
