/* fact08x.c - fact 8 of doc/facts.txt, in an X window.
 *
 *   26 is a nontotient and a noncototient: no n has phi(n) = 26 and no
 *   n has n - phi(n) = 26.
 *
 *   ./fact08x       a chart of the even values 2 to 60: up, a stack of
 *                   every n with phi(n) equal to the value, down, every
 *                   n with n - phi(n) equal to it. 26 has an empty
 *                   column both ways (14 is empty only up, 10 only down)
 *   ./fact08x N     the values around N instead (1 to 2000; odd N shows
 *                   the odd values), with the n found for N listed
 *
 * Every n is searched for: phi(n) = m needs n <= 2m^2, and n - phi(n) =
 * m > 1 needs n <= m^2 (see fact08.c). Left and right (or - and +) step
 * N by 2; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXN 2000
#define NCOL 30
#define MAXS 64

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, CELL = 0x2a2e36,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       HOT = 0xffb347, DARK = 0x14161a };

static unsigned *phi, top;
static int n = 26;
static unsigned sol[2][NCOL][MAXS];    /* the n found, up (0) and down (1) */
static int cnt[2][NCOL], m0;

static void sieve(unsigned t)
{
  unsigned x, p;
  top = t;
  phi = malloc((t + 1) * sizeof *phi);
  if (!phi) { fputs("fact08x: out of memory\n", stderr); exit(1); }
  for (x = 0; x <= t; x++) phi[x] = x;
  for (p = 2; p <= t; p++)
    if (phi[p] == p)
      for (x = p; x <= t; x += p) phi[x] -= phi[x] / p;
}

/* the columns m0, m0 + 2, ... and every n that lands in them */
static void search(void)
{
  unsigned x, lim;
  int i;
  m0 = n <= 2 * NCOL ? (n % 2 ? 1 : 2) : n - NCOL;
  if (m0 + 2 * (NCOL - 1) > MAXN + 1) m0 = MAXN + 1 - 2 * (NCOL - 1) - (n % 2 == MAXN % 2);
  memset(cnt, 0, sizeof cnt);
  lim = 2u * (m0 + 2 * NCOL) * (m0 + 2 * NCOL);
  if (lim > top) lim = top;
  for (x = 1; x <= lim; x++) {
    int v[2] = { (int)phi[x], (int)(x - phi[x]) }, k;
    for (k = 0; k < 2; k++) {
      if (k == 1 && v[k] == 1) continue;          /* the primes: too many to stack */
      if (v[k] < m0 || (v[k] - m0) % 2) continue;
      i = (v[k] - m0) / 2;
      if (i < NCOL && cnt[k][i] < MAXS) sol[k][i][cnt[k][i]++] = x;
      else if (i < NCOL) cnt[k][i]++;
    }
  }
}

static void ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  int tw = (int)strlen(s) * FW_CHAR_W;
  if (w >= tw + 2) fw_text(x + (w - tw) / 2, y, s, rgb);
}

static void draw(int w, int h)
{
  int top0 = MARGIN + 3 * (FW_CHAR_H + 4), bottom = 3 * (FW_CHAR_H + 6) + 8;
  int cw = (w - 2 * MARGIN - 12 * FW_CHAR_W) / NCOL, x0 = MARGIN + 12 * FW_CHAR_W;
  int half[2], axis, most[2] = { 1, 1 }, ch, i, k, j, sel = (n - m0) / 2, y, len, room;
  char buf[400];

  for (k = 0; k < 2; k++)
    for (i = 0; i < NCOL; i++) if (cnt[k][i] > most[k]) most[k] = cnt[k][i];
  if (most[1] < 2) most[1] = 2;               /* room for "all p" at m = 1 */
  room = h - top0 - bottom - FW_CHAR_H - 12;
  ch = room / (most[0] + most[1]);
  if (ch > 2 * FW_CHAR_H) ch = 2 * FW_CHAR_H;
  if (ch < 1) ch = 1;
  half[0] = most[0] * ch;
  half[1] = most[1] * ch;
  if (half[0] + half[1] > room) { half[0] = room * most[0] / (most[0] + most[1]); half[1] = room - half[0]; }
  axis = top0 + (room - half[0] - half[1]) / 3 + half[0];

  fw_fill(0, 0, w, h, BG);
  if (n == 26)
    fw_text(MARGIN, MARGIN, "fact 8: 26 is a nontotient and a noncototient: no n has "
            "phi(n) = 26 and no n has n - phi(n) = 26", FG);
  else {
    snprintf(buf, sizeof buf, "%d is a %s and a %s", n,
             cnt[0][sel] ? "totient" : "nontotient", cnt[1][sel] || n == 1 ? "cototient" :
             "noncototient");
    fw_text(MARGIN, MARGIN, buf, FG);
  }
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "left/right: the value 2 before or after   "
          "escape or q: quit", DIM);

  fw_text(MARGIN, axis - 2 * FW_CHAR_H - 4, "phi(n)", GREENFG);
  fw_text(MARGIN, axis - FW_CHAR_H - 2, "= m", GREENFG);
  fw_text(MARGIN, axis + FW_CHAR_H + 12, "n - phi(n)", BLUEFG);
  fw_text(MARGIN, axis + 2 * FW_CHAR_H + 14, "= m", BLUEFG);
  fw_text(MARGIN, axis + 6, "m", DIM);
  for (i = 0; i < NCOL; i++) {
    int m = m0 + 2 * i, x = x0 + i * cw, pad = cw > 6;
    unsigned lab = m == 26 ? HOT : i == sel ? FG : DIM;
    if (i == sel) fw_fill(x, axis - half[0] - 4, cw, half[0] + half[1] + FW_CHAR_H + 20, 0x1c1f26);
    snprintf(buf, sizeof buf, "%d", m);
    ctext(x, axis + 6, cw, buf, lab);
    for (k = 0; k < 2; k++) {
      int base = k ? axis + FW_CHAR_H + 12 : axis, c = cnt[k][i];
      if (k == 1 && m == 1) {        /* x - phi(x) = 1 for every prime */
        ctext(x, base + 2, cw, "all", BLUEFG);
        ctext(x, base + 2 + FW_CHAR_H, cw, "p", BLUEFG);
        continue;
      }
      if (!c) {
        int ey = k ? base : base - ch;
        fw_frame(x + pad, ey, cw - 2 * pad, ch, m == 26 ? 2 : 1, m == 26 ? HOT : DIM);
        continue;
      }
      for (j = 0; j < c && j < MAXS && (j + 1) * ch <= half[k]; j++) {
        int cy = k ? base + j * ch : base - (j + 1) * ch;
        fw_fill(x + pad, cy + (ch > 4), cw - 2 * pad, ch - (ch > 4), k ? BLUE : GREEN);
        snprintf(buf, sizeof buf, "%u", sol[k][i][j]);
        if (ch >= FW_CHAR_H + 1) ctext(x + pad, cy + (ch - FW_CHAR_H) / 2 + 1, cw - 2 * pad, buf, FG);
      }
    }
  }

  /* the n found for N */
  y = h - bottom + 8;
  for (k = 0; k < 2; k++, y += FW_CHAR_H + 6) {
    len = snprintf(buf, sizeof buf, k ? "n - phi(n) = %d:" : "phi(n) = %d:", n);
    if (k && n == 1) snprintf(buf + len, sizeof buf - len, " every prime n (p - phi(p) = 1)");
    else if (!cnt[k][sel])
      snprintf(buf + len, sizeof buf - len, " no n at all (searched n up to %d)",
               k ? n * n : 2 * n * n);
    else
      for (j = 0; j < cnt[k][sel] && j < MAXS && len < 300; j++)
        len += snprintf(buf + len, sizeof buf - len, j ? ", %u" : " %u", sol[k][sel][j]);
    fw_text(MARGIN, y, buf, cnt[k][sel] || (k && n == 1) ? (k ? BLUEFG : GREENFG) :
            n == 26 ? HOT : FG);
  }
  fw_text(MARGIN, y, "empty columns up: 14 26 34 38 50 ... (and every odd m > 1);  "
          "empty columns down: 10 26 34 50 52 58 ...", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (n + 2 <= MAXN) { n += 2; search(); return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (n - 2 >= 1) { n -= 2; search(); return 1; }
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
      fprintf(stderr, "usage: fact08x [N]   (N from 1 to %d)\n", MAXN);
      return 2;
    }
    n = a;
  }
  sieve(2u * (MAXN + 2 * NCOL) * (MAXN + 2 * NCOL));
  search();
  if (fw_open("twentysix fact 8: a nontotient and a noncototient", 1000, 640)) {
    fputs("fact08x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
