/* fact21x.c - fact 21 of doc/facts.txt, in an X window.
 *
 *   Iron is element 26, in group 8 and period 4, with electron
 *   configuration [Ar] 3d6 4s2.
 *
 *   ./fact21x       the periodic table, each element placed by the period
 *                   and group the Madelung rule gives it, coloured by the
 *                   subshell it fills (s, p, d, f), the elements up to Z
 *                   lit and Z itself, iron, in orange; beside it the
 *                   subshells 1s to 7p as boxes with an up and a down
 *                   arrow for each electron, numbered in filling order;
 *                   under that how much of the Earth is iron
 *   ./fact21x Z     start at element Z instead (1 to 118)
 *
 * Earth numbers from Guinness World Records, "Most common element of the
 * Earth (by mass)": 32.1% of the Earth's mass is iron, the core is 88.8%
 * iron. Left and right (or - and +) step Z; escape or q quits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define NSUB 19

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       LATER = 0x1e2127, HOT = 0xffb347, DARK = 0x14161a };

/* fill and text colour by block s p d f */
static const unsigned BLK[4] = { 0x2f6b3f, 0x2f4f7f, 0x3f4656, 0x553f7a };
static const unsigned BLKFG[4] = { 0x6fdc6f, 0x7fb4ff, 0xb8c0cc, 0xc0a0ff };

static const char *SYM[119] = { "",
  "H", "He", "Li", "Be", "B", "C", "N", "O", "F", "Ne", "Na", "Mg", "Al", "Si",
  "P", "S", "Cl", "Ar", "K", "Ca", "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni",
  "Cu", "Zn", "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y", "Zr", "Nb",
  "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn", "Sb", "Te", "I", "Xe",
  "Cs", "Ba", "La", "Ce", "Pr", "Nd", "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho",
  "Er", "Tm", "Yb", "Lu", "Hf", "Ta", "W", "Re", "Os", "Ir", "Pt", "Au", "Hg",
  "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th", "Pa", "U", "Np",
  "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm", "Md", "No", "Lr", "Rf", "Db", "Sg",
  "Bh", "Hs", "Mt", "Ds", "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og" };
static const int ODD[] = { 24, 29, 41, 42, 44, 45, 46, 47, 57, 58, 64, 78, 79,
                           89, 90, 91, 92, 93, 96, 103 };
static const char L[] = "spdf";

static int sn[NSUB], sl[NSUB];            /* subshells in Madelung order */
static int per[119], grp[119], blk[119], fcol[119];
static int z = 26;

static void fill(int zz, int e[NSUB])
{
  int k;
  for (k = 0; k < NSUB; k++) {
    int cap = 2 * (2 * sl[k] + 1);
    e[k] = zz < cap ? zz : cap;
    zz -= e[k];
  }
}

/* period, group (0 = f-block), block and f column of every element */
static void table(void)
{
  int s, n, k = 0, zz, e[NSUB];
  for (s = 1; k < NSUB; s++)
    for (n = (s + 1) / 2; n <= s; n++)
      if (s - n < n && s - n <= 3 && k < NSUB) { sn[k] = n; sl[k] = s - n; k++; }
  for (zz = 1; zz <= 118; zz++) {
    int last = 0;
    fill(zz, e);
    for (k = 0; k < NSUB; k++) if (e[k]) { last = k; if (sn[k] > per[zz]) per[zz] = sn[k]; }
    blk[zz] = sl[last];
    grp[zz] = sl[last] == 0 ? (zz == 2 ? 18 : e[last]) : sl[last] == 1 ? 12 + e[last] :
              sl[last] == 2 ? 2 + e[last] : 0;
    fcol[zz] = sl[last] == 3 ? e[last] : 0;
  }
}

static void ctext(int x, int y, int w, const char *s, unsigned rgb)
{
  fw_text(x + (w - fw_textw(s)) / 2, y, s, rgb);
}

static void periodic(int x0, int y0, int c)
{
  int zz;
  char buf[16];
  for (zz = 1; zz <= 18; zz++) {
    snprintf(buf, sizeof buf, "%d", zz);
    ctext(x0 + (zz - 1) * c, y0 - FW_CHAR_H - 2, c, buf,
          grp[z] == zz ? HOT : DIM);
  }
  for (zz = 1; zz <= 7; zz++) {
    snprintf(buf, sizeof buf, "%d", zz);
    fw_text(x0 - 2 * FW_CHAR_W - 4, y0 + (zz - 1) * c + (c - FW_CHAR_H) / 2, buf,
            per[z] == zz ? HOT : DIM);
  }
  for (zz = 1; zz <= 118; zz++) {
    int x, y, pad = c > 12 ? 1 : 0, two = c >= 2 * FW_CHAR_H + 2;
    unsigned bg = zz <= z ? BLK[blk[zz]] : LATER, fg = zz <= z ? FG : DIM;
    if (grp[zz]) { x = x0 + (grp[zz] - 1) * c; y = y0 + (per[zz] - 1) * c; }
    else { x = x0 + (fcol[zz] + 1) * c; y = y0 + (per[zz] + 1) * c + c / 2; }
    if (zz == z) { bg = HOT; fg = DARK; }
    fw_fill(x + pad, y + pad, c - 2 * pad, c - 2 * pad, bg);
    if (zz == 26 && z != 26) fw_frame(x + pad, y + pad, c - 2 * pad, c - 2 * pad, 2, HOT);
    if (c < 2 * FW_CHAR_W + 2) continue;
    if (two) {
      snprintf(buf, sizeof buf, "%d", zz);
      ctext(x, y + c / 2 - FW_CHAR_H + 1, c, buf, zz == z ? DARK : zz <= z ? BLKFG[blk[zz]] : DIM);
      ctext(x, y + c / 2 + 1, c, SYM[zz], fg);
    } else ctext(x, y + (c - FW_CHAR_H) / 2, c, SYM[zz], fg);
  }
  if (c * 2 > 7 * FW_CHAR_W)
    fw_text(x0, y0 + 7 * c + c / 2 + (c - FW_CHAR_H) / 2, "f-block", BLKFG[3]);
}

/* an arrow in a box, up or down */
static void arrow(int x, int y, int b, int up, unsigned rgb)
{
  int t = y + b / 6, bt = y + b - b / 6, hw = b / 6 > 2 ? b / 6 : 2, xy[6];
  fw_line(x, t + (up ? hw : 0), x, bt - (up ? 0 : hw), 2, rgb);
  if (up) { xy[0] = x - hw; xy[1] = t + hw + 1; xy[2] = x + hw; xy[3] = t + hw + 1; xy[4] = x; xy[5] = t; }
  else { xy[0] = x - hw; xy[1] = bt - hw - 1; xy[2] = x + hw; xy[3] = bt - hw - 1; xy[4] = x; xy[5] = bt; }
  fw_poly(xy, 3, rgb);
}

/* the subshells as rows n = 1..7, columns s p d f */
static void orbitals(int x0, int y0, int w, int h)
{
  int e[NSUB], k, b, rh, colx[4], last = 0, sw;
  char buf[16];
  fill(z, e);
  for (k = 0; k < NSUB; k++) if (e[k]) last = k;
  b = (w - 2 * FW_CHAR_W - 8 - 3 * 12 - 4 * FW_CHAR_W) / 16;
  rh = (h - FW_CHAR_H - 6) / 7;
  if (b > rh - FW_CHAR_H - 2) b = rh - FW_CHAR_H - 2;
  if (b > 26) b = 26;
  if (b < 6) return;
  if (rh > b + FW_CHAR_H + 20) rh = b + FW_CHAR_H + 20;
  sw = b > 7 * FW_CHAR_W ? b : 7 * FW_CHAR_W;
  colx[0] = x0 + 2 * FW_CHAR_W + 8;
  colx[1] = colx[0] + sw + 12;
  colx[2] = colx[1] + 3 * b + 12;
  colx[3] = colx[2] + 5 * b + 12;
  for (k = 0; k < 4; k++) {
    snprintf(buf, sizeof buf, "%c", L[k]);
    fw_text(colx[k], y0, buf, BLKFG[k]);
  }
  y0 += FW_CHAR_H + 6;
  for (k = 0; k < 7; k++) {
    snprintf(buf, sizeof buf, "%d", k + 1);
    fw_text(x0, y0 + k * rh + FW_CHAR_H + 2 + (b - FW_CHAR_H) / 2, buf, DIM);
  }
  for (k = 0; k < NSUB; k++) {
    int n = sn[k], l = sl[k], m = 2 * l + 1, i, y = y0 + (n - 1) * rh, bx = colx[l];
    unsigned tc = k == last && e[k] ? HOT : e[k] ? BLKFG[l] : DIM;
    snprintf(buf, sizeof buf, "%d%c #%d", n, L[l], k + 1);
    fw_text(bx, y, buf, tc);
    y += FW_CHAR_H + 2;
    for (i = 0; i < m; i++) {
      int x = bx + i * b;
      fw_fill(x + 1, y + 1, b - 2, b - 2, e[k] ? BLK[l] : LATER);
      if (k == last && e[k]) fw_frame(x, y, b, b, 1, HOT);
      if (e[k] > i) arrow(x + b / 3, y, b, 1, k == last ? HOT : FG);
      if (e[k] > m + i) arrow(x + 2 * b / 3, y, b, 0, k == last ? HOT : FG);
    }
  }
  y0 += 7 * rh + 4;
  {
    fw_text(x0, y0, "one box per orbital, one arrow per electron:", DIM);
    fw_text(x0, y0 + FW_CHAR_H + 4, "each takes one up before any takes a down", DIM);
    fw_text(x0, y0 + 2 * (FW_CHAR_H + 4), "#k = filling order, last subshell in orange", DIM);
  }
}

static void bar(int x, int y, int w, int bh, double pct, const char *label)
{
  char buf[80];
  int f = (int)(w * pct / 100), len;
  fw_fill(x, y, w, bh, GRID);
  fw_fill(x, y, f, bh, HOT);
  snprintf(buf, sizeof buf, "%s %.1f%% iron", label, pct);
  len = fw_textw(buf);
  if (len + 12 <= f) fw_text(x + 6, y + (bh - FW_CHAR_H) / 2, buf, DARK);
  else fw_text(x + f + 6, y + (bh - FW_CHAR_H) / 2, buf, FG);
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4) + FW_CHAR_H, below = 5 * (FW_CHAR_H + 6) + 76,
      tw = (w - 2 * MARGIN) * 58 / 100, c, cw, rx, y, e[NSUB], k, i, x, odd = 0;
  char buf[300];

  fw_fill(0, 0, w, h, BG);
  if (z == 26)
    fw_text(MARGIN, MARGIN, "fact 21: iron is element 26, in group 8 and period 4, with "
            "electron configuration [Ar] 3d6 4s2", FG);
  else {
    snprintf(buf, sizeof buf, "element %d, %s: period %d, %s", z, SYM[z], per[z],
             grp[z] ? "group" : "f-block");
    if (grp[z]) snprintf(buf + strlen(buf), sizeof buf - strlen(buf), " %d", grp[z]);
    fw_text(MARGIN, MARGIN, buf, FG);
  }
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "electrons fill by the Madelung rule: lowest n + l "
          "first, then lowest n   left/right: Z   escape/q: quit", DIM);

  c = (tw - 3 * FW_CHAR_W) / 18;
  if (c * 9.8 > h - top - below) c = (int)((h - top - below) / 9.8);
  if (c < 4) c = 4;
  periodic(MARGIN + 3 * FW_CHAR_W, top, c);
  cw = 3 * FW_CHAR_W + 18 * c;          /* the left column */

  rx = MARGIN + cw + 24;
  orbitals(rx, top - FW_CHAR_H - 2, w - MARGIN - rx, h - top - MARGIN);

  /* the configuration, under the table */
  fill(z, e);
  y = top + (int)(9.8 * c) + 6;
  x = MARGIN;
  snprintf(buf, sizeof buf, "Z = %d %s   filling order:", z, SYM[z]);
  x += fw_text(x, y, buf, FG) + FW_CHAR_W;
  int x1 = x;                       /* where wrapped lines start */
  for (k = 0; k < NSUB && e[k]; k++) {
    snprintf(buf, sizeof buf, "%d%c%d", sn[k], L[sl[k]], e[k]);
    if (x + fw_textw(buf) > MARGIN + cw) { x = x1; y += FW_CHAR_H + 4; }
    fw_text(x, y, buf, k + 1 < NSUB && e[k + 1] ? BLKFG[sl[k]] : HOT);
    x += (fw_textw(buf) + 1 * FW_CHAR_W);
  }
  y += FW_CHAR_H + 8;
  {   /* short form: the subshells past the noble gas, by shell */
    int ng = 0, cum = 0, core[NSUB], n, l, len;
    for (k = 0; k < NSUB; k++) {
      cum += 2 * (2 * sl[k] + 1);
      if ((sl[k] == 1 || k == 0) && cum < z) ng = cum;
    }
    fill(ng, core);
    len = snprintf(buf, sizeof buf, "short form: %s%s%s", ng ? "[" : "", ng ? SYM[ng] : "",
                   ng ? "]" : "");
    for (n = 1; n <= 7; n++)
      for (l = 0; l < n && l <= 3; l++)
        for (k = 0; k < NSUB; k++)
          if (sn[k] == n && sl[k] == l && e[k] > core[k])
            len += snprintf(buf + len, sizeof buf - len, " %d%c%d", n, L[l], e[k]);
    if (grp[z]) snprintf(buf + len, sizeof buf - len, "   period %d, group %d", per[z], grp[z]);
    else snprintf(buf + len, sizeof buf - len, "   period %d, f-block", per[z]);
    fw_fill(MARGIN - 3, y - 2, fw_textw(buf) + 6, FW_CHAR_H + 4, z == 26 ? HOT : GRID);
    fw_text(MARGIN, y, buf, z == 26 ? DARK : FG);
  }
  y += FW_CHAR_H + 8;
  for (i = 0; i < (int)(sizeof ODD / sizeof ODD[0]); i++) odd |= ODD[i] == z;
  if (odd) {
    snprintf(buf, sizeof buf, "%s breaks the rule: its measured ground state differs%s", SYM[z],
             z == 24 ? " ([Ar] 3d5 4s1)" : z == 29 ? " ([Ar] 3d10 4s1)" : "");
    y += fw_wrap(MARGIN, y, cw, buf, BLKFG[3]);
  } else if (z == 26)
    y += fw_wrap(MARGIN, y, cw, "18 in the argon core, then 4s (n+l = 4) takes 2 before 3d "
                 "(n+l = 5) takes 6: group 6 + 2 = 8", DIM);
  else
    y += FW_LINE;

  /* how much of the Earth is iron */
  y += 10;
  if (y + 2 * FW_LINE + 2 * (FW_CHAR_H + 14) <= h) {
    int bh = FW_CHAR_H + 8;
    y += fw_wrap(MARGIN, y, cw, "how much is iron (source: Guinness World Records, most "
                 "common element of the Earth by mass)", DIM);
    bar(MARGIN, y + 3, cw, bh, 32.1, "the Earth's mass:");
    bar(MARGIN, y + 9 + bh, cw, bh, 88.8, "the Earth's core:");
  }
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (z < 118) { z++; return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (z > 1) { z--; return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 1 || v > 118) {
      fputs("usage: fact21x [Z]   (Z from 1 to 118)\n", stderr);
      return 2;
    }
    z = v;
  }
  table();
  if (fw_open("twentysix fact 21: iron, element 26", FW_W, FW_H)) {
    fputs("fact21x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
