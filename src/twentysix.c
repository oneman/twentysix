/* twentysix.c - render the 5x5 lowercase alphabet.
 *
 * Writes, relative to the output directory (argv[1], default "."):
 *   png/5x5/<letter>.png      each letter at native size, 5x5 pixels
 *   png/scaled/<letter>.png   each letter enlarged 20x (100x100)
 *   png/infographic.png       pixel counts, cell usage, Hamming distances
 *   doc/letters5x5.txt        the same information as plain text
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "letters.h"
#include "png.h"

/* ------------------------------------------------------------------ */
/* letter data                                                         */

static int bits[NLETTERS][GRID][GRID];
static int count[NLETTERS];
static int dist[NLETTERS][NLETTERS];
static int usage[GRID][GRID];

static void analyse(void)
{
  int l, m, r, c;

  for (l = 0; l < NLETTERS; l++)
    for (r = 0; r < GRID; r++)
      for (c = 0; c < GRID; c++) {
        bits[l][r][c] = LETTERS[l][r][c] == '#';
        count[l] += bits[l][r][c];
        usage[r][c] += bits[l][r][c];
      }
  for (l = 0; l < NLETTERS; l++)
    for (m = 0; m < NLETTERS; m++)
      for (r = 0; r < GRID; r++)
        for (c = 0; c < GRID; c++)
          dist[l][m] += bits[l][r][c] != bits[m][r][c];
}

static int nearest(int l)
{
  int m, best = -1;

  for (m = 0; m < NLETTERS; m++)
    if (m != l && (best < 0 || dist[l][m] < dist[l][best]))
      best = m;
  return best;
}

struct pair { int a, b, d; };

static int pair_cmp(const void *x, const void *y)
{
  const struct pair *p = x, *q = y;

  if (p->d != q->d)
    return p->d - q->d;
  if (p->a != q->a)
    return p->a - q->a;
  return p->b - q->b;
}

static struct pair pairs[NLETTERS * (NLETTERS - 1) / 2];
static int npairs;

static void sort_pairs(void)
{
  int a, b;

  for (a = 0; a < NLETTERS; a++)
    for (b = a + 1; b < NLETTERS; b++) {
      pairs[npairs].a = a;
      pairs[npairs].b = b;
      pairs[npairs].d = dist[a][b];
      npairs++;
    }
  qsort(pairs, npairs, sizeof pairs[0], pair_cmp);
}

/* ------------------------------------------------------------------ */
/* canvas                                                              */

typedef struct { unsigned char r, g, b; } rgb;

static const rgb BG     = { 0xf7, 0xf5, 0xf0 };
static const rgb INK    = { 0x1f, 0x24, 0x30 };
static const rgb MUTED  = { 0x6b, 0x6f, 0x7a };
static const rgb OFF    = { 0xe4, 0xe0, 0xd6 };
static const rgb CARD   = { 0xff, 0xff, 0xff };
static const rgb ONLY_A = { 0xd9, 0x62, 0x2b };
static const rgb ONLY_B = { 0x2b, 0x6c, 0xd9 };
static const rgb WHITE  = { 0xff, 0xff, 0xff };

static int CW, CH;
static unsigned char *canvas;

static void put(int x, int y, rgb col)
{
  unsigned char *p;

  if (x < 0 || y < 0 || x >= CW || y >= CH)
    return;
  p = canvas + ((size_t)y * CW + x) * 3;
  p[0] = col.r;
  p[1] = col.g;
  p[2] = col.b;
}

static void rect(int x, int y, int w, int h, rgb col)
{
  int i, j;

  for (j = 0; j < h; j++)
    for (i = 0; i < w; i++)
      put(x + i, y + j, col);
}

static void frame(int x, int y, int w, int h, int t, rgb col)
{
  rect(x, y, w, t, col);
  rect(x, y + h - t, w, t, col);
  rect(x, y, t, h, col);
  rect(x + w - t, y, t, h, col);
}

static rgb mix(rgb a, rgb b, double t)
{
  rgb o;

  if (t < 0) t = 0;
  if (t > 1) t = 1;
  o.r = (unsigned char)(a.r + (b.r - a.r) * t + 0.5);
  o.g = (unsigned char)(a.g + (b.g - a.g) * t + 0.5);
  o.b = (unsigned char)(a.b + (b.b - a.b) * t + 0.5);
  return o;
}

/* ------------------------------------------------------------------ */
/* text: the 5x5 letters themselves, plus 3x5 digits and punctuation   */

static const char *const DIGITS[10][GRID] = {
  { "###", "#.#", "#.#", "#.#", "###" }, { ".#.", "##.", ".#.", ".#.", "###" },
  { "###", "..#", "###", "#..", "###" }, { "###", "..#", ".##", "..#", "###" },
  { "#.#", "#.#", "###", "..#", "..#" }, { "###", "#..", "###", "..#", "###" },
  { "###", "#..", "###", "#.#", "###" }, { "###", "..#", "..#", ".#.", ".#." },
  { "###", "#.#", "###", "#.#", "###" }, { "###", "#.#", "###", "..#", "###" },
};

static const struct { char ch; const char *rows[GRID]; } PUNCT[] = {
  { '.', { ".", ".", ".", ".", "#" } },
  { ',', { "..", "..", "..", ".#", "#." } },
  { ':', { ".", "#", ".", "#", "." } },
  { '-', { "...", "...", "###", "...", "..." } },
  { '=', { "...", "###", "...", "###", "..." } },
  { '/', { "..#", "..#", ".#.", "#..", "#.." } },
  { '(', { ".#", "#.", "#.", "#.", ".#" } },
  { ')', { "#.", ".#", ".#", ".#", "#." } },
  { '>', { "#..", ".#.", "..#", ".#.", "#.." } },
};

/* Fill rows[] with the glyph for ch and return its width (0 = space). */
static int glyph(char ch, const char *rows[GRID], int *first)
{
  size_t i;
  int r, c, lo = GRID, hi = -1;

  *first = 0;
  if (ch >= 'a' && ch <= 'z') {
    for (r = 0; r < GRID; r++) {
      rows[r] = LETTERS[ch - 'a'][r];
      for (c = 0; c < GRID; c++)
        if (rows[r][c] == '#') {
          if (c < lo) lo = c;
          if (c > hi) hi = c;
        }
    }
    *first = lo;
    return hi - lo + 1;
  }
  if (ch >= '0' && ch <= '9') {
    for (r = 0; r < GRID; r++)
      rows[r] = DIGITS[ch - '0'][r];
    return 3;
  }
  for (i = 0; i < sizeof PUNCT / sizeof PUNCT[0]; i++)
    if (PUNCT[i].ch == ch) {
      for (r = 0; r < GRID; r++)
        rows[r] = PUNCT[i].rows[r];
      return (int)strlen(rows[0]);
    }
  return 0;
}

/* Draw s with pixel size `s`; returns the advance width in pixels. */
static int text(int x, int y, const char *str, int s, rgb col)
{
  const char *rows[GRID];
  int x0 = x, w, first, r, c;

  for (; *str; str++) {
    w = glyph(*str, rows, &first);
    if (w == 0) {
      x += 3 * s;
      continue;
    }
    for (r = 0; r < GRID; r++)
      for (c = 0; c < w; c++)
        if (rows[r][first + c] == '#')
          rect(x + c * s, y + r * s, s, s, col);
    x += (w + 1) * s;
  }
  return x - x0 - s;
}

static int text_width(const char *str, int s)
{
  const char *rows[GRID];
  int w = 0, g, first;

  for (; *str; str++) {
    g = glyph(*str, rows, &first);
    w += g ? (g + 1) * s : 3 * s;
  }
  return w - s;
}

/* Draw letter l as a cs-pixel grid with a gap between cells. If other >= 0,
 * colour cells by difference: both on = ink, only l = orange, only other =
 * blue. */
static void draw_letter(int x, int y, int l, int other, int cs, int gap)
{
  int r, c, a, b;
  rgb col;

  for (r = 0; r < GRID; r++)
    for (c = 0; c < GRID; c++) {
      a = bits[l][r][c];
      b = other >= 0 ? bits[other][r][c] : a;
      if (a && b) col = INK;
      else if (a) col = ONLY_A;
      else if (b) col = ONLY_B;
      else col = OFF;
      rect(x + c * cs, y + r * cs, cs - gap, cs - gap, col);
    }
}

/* Colour ramp for Hamming distance: close pairs are hot. */
static rgb dist_color(int d, int lo, int hi)
{
  static const rgb HOT = { 0xc2, 0x41, 0x0c };
  static const rgb MID = { 0xf6, 0xc3, 0x6b };
  static const rgb FAR = { 0xe9, 0xee, 0xf5 };
  double t = hi > lo ? (double)(d - lo) / (hi - lo) : 0;

  return t < 0.5 ? mix(HOT, MID, t * 2) : mix(MID, FAR, (t - 0.5) * 2);
}

/* ------------------------------------------------------------------ */
/* outputs                                                             */

static void mkdirs(const char *path)
{
  if (mkdir(path, 0755) != 0 && errno != EEXIST) {
    perror(path);
    exit(1);
  }
}

static void write_letter_pngs(const char *out)
{
  enum { S = 20 };
  unsigned char small[GRID * GRID], big[GRID * S * GRID * S];
  char path[4096];
  int l, x, y;

  for (l = 0; l < NLETTERS; l++) {
    for (y = 0; y < GRID; y++)
      for (x = 0; x < GRID; x++)
        small[y * GRID + x] = bits[l][y][x] ? 0 : 255;
    for (y = 0; y < GRID * S; y++)
      for (x = 0; x < GRID * S; x++)
        big[y * GRID * S + x] = small[(y / S) * GRID + x / S];
    snprintf(path, sizeof path, "%s/png/5x5/%c.png", out, 'a' + l);
    if (png_write(path, GRID, GRID, 1, small))
      exit(1);
    snprintf(path, sizeof path, "%s/png/scaled/%c.png", out, 'a' + l);
    if (png_write(path, GRID * S, GRID * S, 1, big))
      exit(1);
  }
}

static void write_infographic(const char *out)
{
  enum { W = 1600, M = 56 };
  char buf[256], path[4096];
  int l, r, c, i, x, y, y0, ymax, cx, maxc = 0, minc = GRID * GRID, total = 0;
  int dlo = 99, dhi = 0, dsum = 0;

  CW = W;
  CH = 2400;
  canvas = malloc((size_t)CW * CH * 3);
  if (!canvas)
    exit(1);
  rect(0, 0, CW, CH, BG);

  for (l = 0; l < NLETTERS; l++) {
    if (count[l] > maxc) maxc = count[l];
    if (count[l] < minc) minc = count[l];
    total += count[l];
  }
  for (i = 0; i < npairs; i++) {
    if (pairs[i].d < dlo) dlo = pairs[i].d;
    if (pairs[i].d > dhi) dhi = pairs[i].d;
    dsum += pairs[i].d;
  }

  /* title */
  y = M;
  text(M, y, "twentysix", 12, INK);
  y += 5 * 12 + 24;
  text(M, y, "the lowercase alphabet drawn on a 5x5 grid, 25 cells per letter", 3, MUTED);
  y += 15 + 48;

  /* section 1: the letters with pixel counts */
  text(M, y, "letters and pixel counts", 4, INK);
  y += 20 + 24;
  {
    const int cols = 13, gap = 14;
    const int cardw = (W - 2 * M - (cols - 1) * gap) / cols;
    const int cs = 15, gw = GRID * cs - 2;
    const int cardh = 12 + gw + 14 + 20 + 12 + 8 + 14;

    for (l = 0; l < NLETTERS; l++) {
      int cxl = M + (l % cols) * (cardw + gap);
      int cy = y + (l / cols) * (cardh + gap);
      int gx = cxl + (cardw - gw) / 2;
      char name[2] = { (char)('a' + l), 0 };

      rect(cxl, cy, cardw, cardh, CARD);
      draw_letter(gx, cy + 12, l, -1, cs, 2);
      text(gx, cy + 12 + gw + 14, name, 4, INK);
      snprintf(buf, sizeof buf, "%d", count[l]);
      text(gx + gw - text_width(buf, 4), cy + 12 + gw + 14, buf, 4, MUTED);
      rect(gx, cy + 12 + gw + 14 + 20 + 12, gw, 8, OFF);
      rect(gx, cy + 12 + gw + 14 + 20 + 12, gw * count[l] / maxc, 8,
           count[l] == maxc ? ONLY_A : count[l] == minc ? ONLY_B : INK);
    }
    y += 2 * cardh + gap;
  }
  y += 12;
  snprintf(buf, sizeof buf,
           "%d pixels in all, %.1f per letter, from %d to %d. bars: blue fewest, orange most",
           total, (double)total / NLETTERS, minc, maxc);
  text(M, y, buf, 3, MUTED);
  y += 15 + 56;

  /* section 2 left: Hamming distance matrix */
  y0 = y;
  text(M, y, "how different the letters are", 4, INK);
  y += 20 + 14;
  text(M, y, "hamming distance: cells that differ between two letters", 3, MUTED);
  y += 15 + 28;
  {
    const int cs = 30, lab = 30;
    int mx = M + lab, my = y + lab;

    for (l = 0; l < NLETTERS; l++) {
      char name[2] = { (char)('a' + l), 0 };
      int tw = text_width(name, 3);

      text(mx + l * cs + (cs - tw) / 2, y + 4, name, 3, INK);
      text(M + (lab - tw) / 2 - 4, my + l * cs + 8, name, 3, INK);
    }
    for (r = 0; r < NLETTERS; r++) {
      int nn = nearest(r);

      for (c = 0; c < NLETTERS; c++) {
        int px = mx + c * cs, py = my + r * cs, d = dist[r][c];
        rgb col;

        if (r == c) {
          rect(px, py, cs - 1, cs - 1, OFF);
          continue;
        }
        col = dist_color(d, dlo, dhi);
        rect(px, py, cs - 1, cs - 1, col);
        snprintf(buf, sizeof buf, "%d", d);
        text(px + (cs - 1 - text_width(buf, 2)) / 2, py + 10, buf, 2,
             (d - dlo) * 3 < (dhi - dlo) ? WHITE : INK);
        if (dist[r][c] == dist[r][nn])
          frame(px, py, cs - 1, cs - 1, 2, INK);
      }
    }
    y = my + NLETTERS * cs + 20;

    /* colour legend */
    for (i = 0; i <= 200; i++) {
      double d = dlo + (dhi - dlo) * i / 200.0;
      rect(mx + i * 2, y, 2, 16, dist_color((int)(d + 0.5), dlo, dhi));
    }
    snprintf(buf, sizeof buf, "%d", dlo);
    text(mx, y + 26, buf, 3, INK);
    snprintf(buf, sizeof buf, "%d", dhi);
    text(mx + 402 - text_width(buf, 3), y + 26, buf, 3, INK);
    text(mx + 402 + 24, y, "outlined: nearest", 3, MUTED);
    text(mx + 402 + 24, y + 22, "neighbour of the row", 3, MUTED);
    y += 26 + 15;
    snprintf(buf, sizeof buf, "distances range %d to %d, mean %.2f over %d pairs",
             dlo, dhi, (double)dsum / npairs, npairs);
    text(mx, y + 24, buf, 3, MUTED);
    ymax = y + 24 + 15;
  }

  /* section 2 right: closest pairs and cell usage */
  cx = M + 30 + NLETTERS * 30 + 72;
  y = y0;
  text(cx, y, "closest pairs", 4, INK);
  y += 20 + 14;
  text(cx, y, "third grid: the two letters overlaid", 3, MUTED);
  y += 15 + 10;
  x = cx;
  rect(x, y + 2, 12, 12, INK);
  x += 20 + text(x + 20, y, "both", 3, MUTED) + 24;
  rect(x, y + 2, 12, 12, ONLY_A);
  x += 20 + text(x + 20, y, "first only", 3, MUTED) + 24;
  rect(x, y + 2, 12, 12, ONLY_B);
  text(x + 20, y, "second only", 3, MUTED);
  y += 15 + 28;
  {
    const int cs = 9, gw = GRID * cs;

    for (i = 0; i < 12; i++) {
      const struct pair *p = &pairs[i];
      char lbl[8];

      x = cx;
      snprintf(lbl, sizeof lbl, "%c %c", 'a' + p->a, 'a' + p->b);
      text(x, y + 14, lbl, 3, INK);
      x += 64;
      draw_letter(x, y, p->a, -1, cs, 1);
      x += gw + 12;
      draw_letter(x, y, p->b, -1, cs, 1);
      x += gw + 12;
      text(x, y + 14, "=", 3, MUTED);
      x += 9 + 12;
      draw_letter(x, y, p->a, p->b, cs, 1);
      x += gw + 20;
      snprintf(buf, sizeof buf, "%d", p->d);
      text(x, y + 10, buf, 5, dist_color(p->d, dlo, dhi).r > 0xe0 ? INK : dist_color(p->d, dlo, dhi));
      x += 40;
      snprintf(buf, sizeof buf, "%s", p->d == 1 ? "cell" : "cells");
      text(x, y + 14, buf, 3, MUTED);
      y += gw + 12;
    }
  }
  y += 36;
  text(cx, y, "cell usage", 4, INK);
  y += 20 + 14;
  text(cx, y, "how many letters use each cell", 3, MUTED);
  y += 15 + 24;
  {
    const int cs = 52;
    int umax = 0;

    for (r = 0; r < GRID; r++)
      for (c = 0; c < GRID; c++)
        if (usage[r][c] > umax) umax = usage[r][c];
    for (r = 0; r < GRID; r++)
      for (c = 0; c < GRID; c++) {
        int u = usage[r][c];
        rgb col = mix(CARD, INK, (double)u / umax);

        rect(cx + c * cs, y + r * cs, cs - 3, cs - 3, col);
        snprintf(buf, sizeof buf, "%d", u);
        text(cx + c * cs + (cs - 3 - text_width(buf, 3)) / 2, y + r * cs + 17,
             buf, 3, u * 2 > umax ? WHITE : INK);
      }
    y += GRID * cs + 20;
    text(cx, y, "rows 0-1: ascenders. rows 2-4: x-height.", 3, MUTED);
    text(cx, y + 24, "g is the a flipped top to bottom.", 3, MUTED);
    y += 24 + 15;
  }
  if (y > ymax)
    ymax = y;

  snprintf(path, sizeof path, "%s/png/infographic.png", out);
  if (png_write(path, CW, ymax + M, 3, canvas))
    exit(1);
  free(canvas);
}

static void write_text(const char *out)
{
  char path[4096];
  FILE *f;
  int l, m, r, c, i;

  snprintf(path, sizeof path, "%s/doc/letters5x5.txt", out);
  f = fopen(path, "w");
  if (!f) {
    perror(path);
    exit(1);
  }
  fprintf(f, "lowercase letters on a 5x5 grid (generated by src/twentysix.c)\n\n");
  for (i = 0; i < NLETTERS; i += 13) {
    for (r = 0; r < GRID; r++) {
      for (l = i; l < i + 13 && l < NLETTERS; l++) {
        for (c = 0; c < GRID; c++)
          fputc(bits[l][r][c] ? '#' : '.', f);
        fputs(l + 1 < i + 13 ? "  " : "", f);
      }
      fputc('\n', f);
    }
    for (l = i; l < i + 13 && l < NLETTERS; l++)
      fprintf(f, "%c %2d%s", 'a' + l, count[l], l + 1 < i + 13 ? "   " : "");
    fputs("\n\n", f);
  }
  fprintf(f, "letter  pixels  nearest  distance\n");
  for (l = 0; l < NLETTERS; l++) {
    int nn = nearest(l);

    char near[NLETTERS + 1];
    int n = 0;

    for (m = 0; m < NLETTERS; m++)
      if (m != l && dist[l][m] == dist[l][nn])
        near[n++] = (char)('a' + m);
    near[n] = 0;
    fprintf(f, "%c       %2d      %-9s%d\n", 'a' + l, count[l], near, dist[l][nn]);
  }
  fprintf(f, "\nhamming distance matrix\n\n   ");
  for (m = 0; m < NLETTERS; m++)
    fprintf(f, "  %c", 'a' + m);
  fputc('\n', f);
  for (l = 0; l < NLETTERS; l++) {
    fprintf(f, "%c  ", 'a' + l);
    for (m = 0; m < NLETTERS; m++)
      if (l == m)
        fprintf(f, "  -");
      else
        fprintf(f, "%3d", dist[l][m]);
    fputc('\n', f);
  }
  fprintf(f, "\ncell usage (letters lighting each cell)\n\n");
  for (r = 0; r < GRID; r++) {
    for (c = 0; c < GRID; c++)
      fprintf(f, "%3d", usage[r][c]);
    fputc('\n', f);
  }
  fprintf(f, "\nclosest pairs\n\n");
  for (i = 0; i < npairs && pairs[i].d <= pairs[11].d; i++)
    fprintf(f, "%c %c  %d\n", 'a' + pairs[i].a, 'a' + pairs[i].b, pairs[i].d);
  fclose(f);
}

int main(int argc, char **argv)
{
  const char *out = argc > 1 ? argv[1] : ".";
  char path[4096];

  analyse();
  sort_pairs();

  snprintf(path, sizeof path, "%s/png", out);
  mkdirs(path);
  snprintf(path, sizeof path, "%s/png/5x5", out);
  mkdirs(path);
  snprintf(path, sizeof path, "%s/png/scaled", out);
  mkdirs(path);
  snprintf(path, sizeof path, "%s/doc", out);
  mkdirs(path);

  write_letter_pngs(out);
  write_infographic(out);
  write_text(out);
  return 0;
}
