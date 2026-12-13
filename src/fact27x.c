/* fact27x.c - fact 27 of doc/facts.txt, in an X window.
 *
 *   Each human foot has 26 bones, and so has the adult spine.
 *
 *   ./fact27x       on the left a right foot seen from above, big toe on
 *                   the left, as a schematic of boxes numbered 1 to 26:
 *                   7 tarsals (blue), 5 metatarsals (green), 14 phalanges
 *                   (grey; the big toe has 2, the others 3). On the right
 *                   the spine from the side: 7 cervical, 12 thoracic and
 *                   5 lumbar vertebrae, then the sacrum and the coccyx,
 *                   numbered 1 to 26.
 *
 * Sources: LibreTexts Medicine, "Tarsals, Metatarsals and Phalanges (The
 * Foot)"; https://en.wikipedia.org/wiki/Human_bones. The shapes are only
 * a schematic. Escape or q quits.
 */
#include <stdio.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define LINE (FW_CHAR_H + 6)

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREEN = 0x2f6b3f, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f, BLUEFG = 0x7fb4ff,
       CELL = 0x3a3f4a, CELLFG = 0xaab2c0, PURPLE = 0x4f3f6b, PURPLEFG = 0xb9a3e3 };

/* the foot in a box 100 wide and 210 long, toes up: kind 0 tarsal,
 * 1 metatarsal, 2 phalanx; the calcaneus is drawn as an L, its heel to the left */
static const struct bone { int kind, x, y, w, h; } foot[26] = {
  { 0, 58, 136, 26, 70 },  /* 1 calcaneus */
  { 0, 4, 138, 50, 30 },   /* 2 talus */
  { 0, 0, 118, 55, 17 },   /* 3 navicular */
  { 0, 58, 96, 26, 37 },   /* 4 cuboid */
  { 0, 0, 94, 22, 21 },    /* 5 medial cuneiform */
  { 0, 25, 99, 14, 16 },   /* 6 intermediate cuneiform */
  { 0, 41, 97, 14, 18 },   /* 7 lateral cuneiform */
  { 1, 1, 44, 20, 47 },    /* 8..12 metatarsals 1 to 5 */
  { 1, 25, 46, 14, 50 },
  { 1, 41, 47, 14, 47 },
  { 1, 57, 50, 13, 43 },
  { 1, 72, 54, 12, 39 },
  { 2, 0, 20, 22, 21 },    /* 13, 14 big toe: proximal, distal */
  { 2, 0, 0, 22, 18 },
  { 2, 25, 27, 14, 16 },   /* 15..17 toe 2: proximal, intermediate, distal */
  { 2, 25, 15, 14, 10 },
  { 2, 25, 3, 14, 10 },
  { 2, 41, 30, 14, 15 },   /* toe 3 */
  { 2, 41, 18, 14, 10 },
  { 2, 41, 6, 14, 10 },
  { 2, 57, 35, 13, 13 },   /* toe 4 */
  { 2, 57, 24, 13, 9 },
  { 2, 57, 13, 13, 9 },
  { 2, 72, 41, 12, 11 },   /* toe 5 */
  { 2, 72, 31, 12, 8 },
  { 2, 72, 22, 12, 8 },
};

static void label(int x, int y, int w, int h, int num, unsigned rgb)
{
  char buf[16];
  int tw;
  snprintf(buf, sizeof buf, "%d", num);
  tw = (int)strlen(buf) * FW_CHAR_W;
  if (w >= tw + 2 && h >= FW_CHAR_H - 2)
    fw_text(x + (w - tw) / 2, y + (h - FW_CHAR_H) / 2 + 1, buf, num == 26 ? HOT : rgb);
}

/* a box with rounded corners */
static void rbox(int x, int y, int w, int h, unsigned rgb)
{
  int r = (w < h ? w : h) / 4;
  if (r > 8) r = 8;
  if (r < 2) { fw_fill(x, y, w, h, rgb); return; }
  fw_fill(x + r, y, w - 2 * r, h, rgb);
  fw_fill(x, y + r, w, h - 2 * r, rgb);
  fw_disc(x + r, y + r, r, rgb);
  fw_disc(x + w - r - 1, y + r, r, rgb);
  fw_disc(x + r, y + h - r - 1, r, rgb);
  fw_disc(x + w - r - 1, y + h - r - 1, r, rgb);
}

static void drawfoot(int x0, int y0, int wmax, int hmax)
{
  static const unsigned fill[3] = { BLUE, GREEN, CELL }, fg[3] = { FG, FG, FG };
  int s = hmax * 100 / 210, i;      /* pixels per 100 units */
  if (s > wmax) s = wmax;
  x0 += (wmax - s) / 2;
  for (i = 0; i < 26; i++) {
    const struct bone *b = &foot[i];
    int x = x0 + b->x * s / 100, y = y0 + b->y * s / 100;
    int w = b->w * s / 100 - 1, h = b->h * s / 100 - 1;
    if (i == 0) {                    /* the heel reaches under the talus */
      int heel = y0 + 171 * s / 100, left = x0 + 12 * s / 100;
      rbox(x, y, w, h, fill[0]);
      rbox(left, heel, x + w - left, y + h - heel, fill[0]);
      label(left, heel, x + w - left, y + h - heel, 1, fg[0]);
      continue;
    }
    rbox(x, y, w, h, fill[b->kind]);
    label(x, y, w, h, i + 1, fg[b->kind]);
  }
}

static void drawspine(int x0, int y0, int wmax, int hmax)
{
  /* heights in units: 7 cervical of 14, 12 thoracic of 17, 5 lumbar of
   * 22, the sacrum 56 and the coccyx 22, with a gap of 3 between */
  static const int hgt[5] = { 14, 17, 22, 56, 22 }, cnt[5] = { 7, 12, 5, 1, 1 };
  static const int wid[5] = { 30, 38, 48, 48, 18 };
  static const unsigned fill[5] = { BLUE, GREEN, PURPLE, CELL, CELL };
  static const char *name[5] = { "7 cervical", "12 thoracic", "5 lumbar", "sacrum", "coccyx" };
  int total = 0, g, k, num = 0, y = y0, u100;
  for (g = 0; g < 5; g++) total += cnt[g] * (hgt[g] + 3);
  u100 = hmax * 100 / total;              /* pixels per 100 units */
  if (u100 * 48 / 100 > wmax / 2) u100 = wmax * 100 / 96;
  for (g = 0; g < 5; g++) {
    int gy = y;
    for (k = 0; k < cnt[g]; k++) {
      int h = hgt[g] * u100 / 100, w = wid[g] * u100 / 100, cx = x0 + wmax / 3;
      num++;
      if (g == 3) {                         /* the sacrum, a wedge */
        int xy[8] = { cx - w / 2, y, cx + w / 2, y, cx + w / 5, y + h, cx - w / 5, y + h };
        fw_poly(xy, 4, fill[g]);
      } else if (g == 4) {                  /* the coccyx, a small point */
        int xy[6] = { cx - w / 2, y, cx + w / 2, y, cx, y + h };
        fw_poly(xy, 3, fill[g]);
      } else {
        rbox(cx - w / 2, y, w, h, fill[g]);
      }
      label(cx - w / 2, g == 4 ? y - 2 : y, w, g == 4 ? h / 2 + 4 : h, num, FG);
      y += h + 3 * u100 / 100;
    }
    {
      char buf[40];
      unsigned c = g == 0 ? BLUEFG : g == 1 ? GREENFG : g == 2 ? PURPLEFG : CELLFG;
      int cx = x0 + wmax / 3 + 30 * u100 / 100;
      fw_line(cx, gy, cx, y - 3 * u100 / 100, 1, c);
      snprintf(buf, sizeof buf, "%s", name[g]);
      fw_text(cx + 8, gy + (y - gy - FW_CHAR_H) / 2, buf, c);
    }
  }
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * LINE, bottom = 3 * LINE + 6, half = (w - 3 * MARGIN) / 2, y;

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 27: each human foot has 26 bones (7 tarsals, 5 metatarsals, "
          "14 phalanges), and so has the adult spine", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "escape: quit", DIM);

  fw_text(MARGIN, top, "a right foot from above:", DIM);
  drawfoot(MARGIN, top + LINE + 4, half - 20 * FW_CHAR_W, h - top - LINE - bottom - 12);
  y = top + 3 * LINE;
  fw_fill(MARGIN + half - 18 * FW_CHAR_W, y, 10, 10, BLUE);
  fw_text(MARGIN + half - 16 * FW_CHAR_W, y - 1, "7 tarsals", BLUEFG);
  fw_fill(MARGIN + half - 18 * FW_CHAR_W, y + LINE, 10, 10, GREEN);
  fw_text(MARGIN + half - 16 * FW_CHAR_W, y + LINE - 1, "5 metatarsals", GREENFG);
  fw_fill(MARGIN + half - 18 * FW_CHAR_W, y + 2 * LINE, 10, 10, CELL);
  fw_text(MARGIN + half - 16 * FW_CHAR_W, y + 2 * LINE - 1, "14 phalanges", CELLFG);
  fw_text(MARGIN + half - 16 * FW_CHAR_W, y + 3 * LINE + 4, "  (2 + 3 + 3", CELLFG);
  fw_text(MARGIN + half - 16 * FW_CHAR_W, y + 4 * LINE + 4, "   + 3 + 3)", CELLFG);

  fw_text(2 * MARGIN + half, top, "the adult spine from the side, top down:", DIM);
  drawspine(2 * MARGIN + half, top + LINE + 4, half, h - top - LINE - bottom - 12);

  y = h - bottom + 4;
  fw_text(MARGIN, y, "foot:  7 + 5 + 14 =", FG);
  fw_fill(MARGIN + 20 * FW_CHAR_W - 2, y - 1, 2 * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
  fw_text(MARGIN + 20 * FW_CHAR_W, y, "26", DARK);
  fw_text(2 * MARGIN + half, y, "spine: 7 + 12 + 5 = 24 vertebrae, + sacrum + coccyx =", FG);
  fw_fill(2 * MARGIN + half + 55 * FW_CHAR_W - 2, y - 1, 2 * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
  fw_text(2 * MARGIN + half + 55 * FW_CHAR_W, y, "26", DARK);
  y += LINE + 4;
  fw_text(MARGIN, y, "sources: LibreTexts Medicine, \"Tarsals, Metatarsals and Phalanges "
          "(The Foot)\"; https://en.wikipedia.org/wiki/Human_bones", DIM);
}

static int key(int c)
{
  return c == FW_ESCAPE || c == FW_Q ? -1 : 0;
}

int main(int argc, char **argv)
{
  (void)argv;
  if (argc > 1) {
    fputs("usage: fact27x\n", stderr);
    return 2;
  }
  if (fw_open("twentysix fact 27: the 26 bones of a foot and of the spine", 1000, 640)) {
    fputs("fact27x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
