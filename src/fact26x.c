/* fact26x.c - fact 26 of doc/facts.txt, in an X window.
 *
 *   John Baez counts 26 fundamental dimensionless constants in the
 *   Standard Model and cosmology.
 *
 *   ./fact26x       the 26 as numbered tiles, a row for each kind and a
 *                   colour for each: 6 quark masses, 6 lepton masses,
 *                   4 numbers for the CKM matrix (which mixes the quarks,
 *                   so drawn in the quarks' blue), 4 for the PMNS matrix
 *                   (which mixes the neutrinos, in the leptons' green),
 *                   2 Higgs parameters, 3 gauge couplings and the
 *                   cosmological constant; under them the same 26 as one
 *                   bar, and the sum.
 *
 * Source: https://math.ucr.edu/home/baez/constants.html (his tally;
 * other authors count differently). Escape or q quits.
 */
#include <stdio.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x2a2e36, BLUEDIM = 0x1f3350, GREENDIM = 0x1f3f28, HIGGS = 0x4f3f6b,
       COSMO = 0x6b2f4f };

static const struct group {
  const char *name; int count; unsigned fill, edge; const char *items[6];
} groups[] = {
  { "6 quark masses", 6, BLUE, BLUE, { "up", "down", "charmed", "strange", "top", "bottom" } },
  { "6 lepton masses", 6, GREEN, GREEN, { "electron", "electron neutrino", "muon",
                                          "mu neutrino", "tau", "tau neutrino" } },
  { "4 CKM (quark mixing)", 4, BLUEDIM, BLUE, { "CKM 1", "CKM 2", "CKM 3", "CKM 4" } },
  { "4 PMNS (neutrino mixing)", 4, GREENDIM, GREEN, { "PMNS 1", "PMNS 2", "PMNS 3", "PMNS 4" } },
  { "2 Higgs", 2, HIGGS, HIGGS, { "Higgs boson mass", "Higgs field expectation value" } },
  { "3 gauge couplings", 3, CELL, DIM, { "U(1)", "SU(2)", "strong" } },
  { "1 cosmological constant", 1, COSMO, COSMO, { "cosmological constant" } },
};
#define NG (int)(sizeof groups / sizeof *groups)

/* s in lines at most w wide, broken at spaces, centred */
static void wrap(int x, int y, int w, const char *s, unsigned rgb)
{
  int len = strlen(s);
  char line[64];
  while (len > 0 && w >= 4 * FW_CHAR_W) {
    int k = 0, fit = 0;
    while (k < len && k < 63) {       /* the most whole words that fit */
      k++;
      memcpy(line, s, k);
      line[k] = 0;
      if (fw_textw(line) > w) { k--; break; }
      if (k == len || s[k] == ' ') fit = k;
    }
    if (fit) k = fit;
    if (!k) k = 1;
    memcpy(line, s, k);
    line[k] = 0;
    fw_text(x + (w - fw_textw(line)) / 2, y, line, rgb);
    y += FW_CHAR_H + 1;
    s += k; len -= k;
    while (*s == ' ') { s++; len--; }
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * LINE, bottom = 6 * LINE, lab = 26 * FW_CHAR_W, g, k, x, y, num = 0;
  int tw = (w - 2 * MARGIN - lab) / 6, th = (h - top - bottom) / NG, bw, sum = 0;
  char buf[100];

  if (th > 70) th = 70;
  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 26: John Baez counts 26 fundamental dimensionless constants",
          FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "escape: quit", DIM);

  for (g = 0; g < NG; g++) {
    y = top + g * th;
    fw_text(MARGIN, y + (th - FW_CHAR_H) / 2, groups[g].name, FG);
    for (k = 0; k < groups[g].count; k++) {
      x = MARGIN + lab + k * tw;
      num++;
      fw_fill(x + 2, y + 2, tw - 4, th - 4, groups[g].fill);
      fw_frame(x + 2, y + 2, tw - 4, th - 4, 1, groups[g].edge);
      snprintf(buf, sizeof buf, "%d", num);
      fw_text(x + 6, y + 5, buf, num == 26 ? HOT : FG);
      if (th >= 3 * FW_CHAR_H)
        wrap(x + 4, y + th / 2 - 2, tw - 8, groups[g].items[k], FG);
    }
  }

  /* the 26 in one bar */
  y = h - bottom + 8;
  fw_text(MARGIN, y, "the same 26 in a row:", DIM);
  y += LINE;
  bw = (w - 2 * MARGIN) / 26;
  for (g = 0, num = 0; g < NG; g++)
    for (k = 0; k < groups[g].count; k++, num++) {
      x = MARGIN + num * bw;
      fw_fill(x + 1, y, bw - 2, 24, groups[g].fill);
      fw_frame(x + 1, y, bw - 2, 24, 1, groups[g].edge);
      snprintf(buf, sizeof buf, "%d", num + 1);
      if (fw_textw(buf) < bw - 2)
        fw_text(x + (bw - fw_textw(buf)) / 2, y + 6, buf, num == 25 ? HOT : FG);
    }
  y += 24 + 8;
  x = MARGIN;
  for (g = 0; g < NG; g++) {
    sum += groups[g].count;
    snprintf(buf, sizeof buf, "%d %s ", groups[g].count, g + 1 < NG ? "+" : "=");
    fw_text(x, y, buf, FG);
    x += fw_textw(buf);
  }
  snprintf(buf, sizeof buf, "%d", sum);
  fw_fill(x - 2, y - 1, fw_textw(buf) + 4, FW_CHAR_H + 2, HOT);
  fw_text(x, y, buf, DARK);
  y += LINE;
  fw_text(MARGIN, y, "masses divided by the Planck mass; Baez calls 26 his best guess, and "
          "others count differently", DIM);
  y += LINE;
  fw_text(MARGIN, y, "source: https://math.ucr.edu/home/baez/constants.html", DIM);
}

static int key(int c)
{
  return c == FW_ESCAPE || c == FW_Q ? -1 : 0;
}

int main(int argc, char **argv)
{
  (void)argv;
  if (argc > 1) {
    fputs("usage: fact26x\n", stderr);
    return 2;
  }
  if (fw_open("twentysix fact 26: Baez's 26 dimensionless constants", FW_W, FW_H)) {
    fputs("fact26x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
