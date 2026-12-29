/* hexfig.h - hexagonal numbers drawn as dots, for the windows of facts
 * 59 and 60. The kth is k nested hexagons with one corner in common, with
 * 1, 2, ... k dots along a side. Include after factwin.h, factx.h and
 * hexnum.h. */
#ifndef HEXFIG_H
#define HEXFIG_H

/* the size of the kth with dots u apart, corner dot centre to dot centre */
static inline int hf_width(int k, int u) { return (k - 1) * u * 1732 / 1000; }
static inline int hf_height(int k, int u) { return (k - 1) * u * 2; }

/* the kth with its common corner at the bottom, at cx, cy */
static inline void hf_draw(int cx, int cy, int k, int u, unsigned line, unsigned dot)
{
  /* once round from the common corner, x in units of sqrt(3) u / 2 and y
   * of u / 2 */
  static const int dx[6] = { 1, 0, -1, -1, 0, 1 }, dy[6] = { -1, -2, -1, 1, 2, 1 };
  int pass, s, e, i, r = u / 4 < 2 ? 2 : u / 4;
  for (pass = 0; pass < 2; pass++)
    for (s = 2; s <= k; s++) {
      int x = 0, y = 0;
      for (e = 0; e < 6; e++)
        for (i = 1; i < s; i++) {
          int nx = x + dx[e], ny = y + dy[e];
          int px = cx + nx * u * 866 / 1000, py = cy + ny * u / 2;
          if (pass) fw_disc(px, py, r, dot);
          else fw_line(cx + x * u * 866 / 1000, cy + y * u / 2, px, py, u > 24 ? 3 : 1, line);
          x = nx; y = ny;
        }
    }
  fw_disc(cx, cy, r, dot);
}

static inline int hf_root(int h) { int k = 1; while (hx_num(k) < h) k++; return k; }

/* c hexagonal numbers side by side in a box, each with its value under
 * it and a + between, as large as fits up to dots maxu apart */
static inline void hf_row(int x, int y, int w, int h, const int *part, int c, int maxu,
                          unsigned line, unsigned dot, unsigned text)
{
  int u, i, gap = 4 * FW_CHAR_W, total, tall, base;
  char buf[16];
  for (u = maxu; u > 4; u--) {
    for (total = tall = i = 0; i < c; i++) {
      int k = hf_root(part[i]), fw = hf_width(k, u) + u;
      total += (fw < 3 * FW_CHAR_W ? 3 * FW_CHAR_W : fw) + (i ? gap : 0);
      if (hf_height(k, u) + u > tall) tall = hf_height(k, u) + u;
    }
    if (total <= w && tall + FW_CHAR_H + 8 <= h) break;
  }
  base = y + tall;
  for (i = 0; i < c; i++) {
    int k = hf_root(part[i]), fw = hf_width(k, u) + u;
    if (fw < 3 * FW_CHAR_W) fw = 3 * FW_CHAR_W;
    if (i) { fx_ctext(x, base + 8, gap, "+", text); x += gap; }
    hf_draw(x + fw / 2, base - u / 2, k, u, line, dot);
    snprintf(buf, sizeof buf, "%d", part[i]);
    fx_ctext(x - FW_CHAR_W, base + 8, fw + 2 * FW_CHAR_W, buf, text);
    x += fw;
  }
}

#endif
