/* fact17x.c - fact 17 of doc/facts.txt, in an X window.
 *
 *   Two of the 13 Archimedean solids have 26 faces: the
 *   rhombicuboctahedron and the truncated cuboctahedron.
 *
 *   ./fact17x       one of the two solids in 3D, its faces filled and lit,
 *                   coloured by their number of sides (triangles blue,
 *                   squares green, hexagons purple, octagons teal), the
 *                   hidden ones culled; beside it the count of its faces,
 *                   corners and edges and the 13 Archimedean solids with
 *                   their face counts, the two with 26 marked
 *
 * Each solid is built from coordinates, every permutation and change of
 * sign of (1, 1, 1 + sqrt2) or (1, 1 + sqrt2, 1 + 2 sqrt2): the edges are
 * the closest pairs and the faces the planes with all corners on one side.
 * Arrows turn it, space shows the other solid, tab shows it as a wire
 * frame (the hidden edges dim); escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define MAXV 48
#define MAXF 26
#define EYE 6.0

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347, DARK = 0x14161a,
       GREY = 0x2a2e36 };

static const unsigned kcol[9] = { 0, 0, 0, 0x7fb4ff, 0x6fdc6f, 0, 0xc49bff, 0, 0x5fd0c8 };
static const char *kname[9] = { 0, 0, 0, "triangles", "squares", 0, "hexagons", 0, "octagons" };

static const struct { const char *name, *conf; int f; } table[13] = {
  { "truncated tetrahedron", "3.6.6", 8 }, { "cuboctahedron", "3.4.3.4", 14 },
  { "truncated cube", "3.8.8", 14 }, { "truncated octahedron", "4.6.6", 14 },
  { "rhombicuboctahedron", "3.4.4.4", 26 }, { "truncated cuboctahedron", "4.6.8", 26 },
  { "snub cube", "3.3.3.3.4", 38 }, { "icosidodecahedron", "3.5.3.5", 32 },
  { "truncated dodecahedron", "3.10.10", 32 }, { "truncated icosahedron", "5.6.6", 32 },
  { "rhombicosidodecahedron", "3.4.5.4", 62 }, { "truncated icosidodecahedron", "4.6.10", 62 },
  { "snub dodecahedron", "3.3.3.3.5", 92 },
};

static struct solid {
  double p[MAXV][3];
  int nv, ne, nf, edge[72][2], face[MAXF][8], sides[MAXF];
} sol[2];

static int which = 0, wire = 0;
static double yaw = 0.5, pitch = 0.35;

static double dist(const double *a, const double *b)
{
  return sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

static void build(struct solid *s, double a, double b, double c)
{
  static const int perm[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 },
                                  { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
  double x[3] = { a, b, c }, best = 1e9, r = sqrt(a * a + b * b + c * c);
  unsigned long long seen[64];
  int p, sg, i, j, k, l, m, ns = 0;

  s->nv = s->ne = s->nf = 0;
  for (p = 0; p < 6; p++)
    for (sg = 0; sg < 8; sg++) {
      double q[3];
      for (i = 0; i < 3; i++) q[i] = x[perm[p][i]] * (sg >> i & 1 ? -1 : 1) / r;
      for (j = 0; j < s->nv && dist(s->p[j], q) > 1e-9; j++) ;
      if (j == s->nv && s->nv < MAXV) memcpy(s->p[s->nv++], q, sizeof q);
    }
  for (i = 0; i < s->nv; i++)
    for (j = i + 1; j < s->nv; j++) if (dist(s->p[i], s->p[j]) < best) best = dist(s->p[i], s->p[j]);
  for (i = 0; i < s->nv; i++)
    for (j = i + 1; j < s->nv; j++)
      if (fabs(dist(s->p[i], s->p[j]) - best) < 1e-9 && s->ne < 72) {
        s->edge[s->ne][0] = i; s->edge[s->ne++][1] = j;
      }
  /* the faces: planes through three corners with every corner on one side */
  for (i = 0; i < s->nv; i++)
    for (j = i + 1; j < s->nv; j++)
      for (k = j + 1; k < s->nv; k++) {
        double u[3], v[3], n[3], cen[3] = { 0, 0, 0 }, ang[8], e1[3], e2[3], len;
        int above = 0, below = 0, on[8], no = 0;
        unsigned long long set = 0;
        for (m = 0; m < 3; m++) { u[m] = s->p[j][m] - s->p[i][m]; v[m] = s->p[k][m] - s->p[i][m]; }
        n[0] = u[1] * v[2] - u[2] * v[1]; n[1] = u[2] * v[0] - u[0] * v[2]; n[2] = u[0] * v[1] - u[1] * v[0];
        if (fabs(n[0]) + fabs(n[1]) + fabs(n[2]) < 1e-12) continue;
        for (l = 0; l < s->nv; l++) {
          double d = n[0] * (s->p[l][0] - s->p[i][0]) + n[1] * (s->p[l][1] - s->p[i][1]) +
                     n[2] * (s->p[l][2] - s->p[i][2]);
          if (d > 1e-9) above++;
          else if (d < -1e-9) below++;
          else { set |= 1ULL << l; if (no < 8) on[no++] = l; }
        }
        if ((above && below) || s->nf >= MAXF) continue;
        for (m = 0; m < ns && seen[m] != set; m++) ;
        if (m < ns) continue;
        seen[ns++] = set;
        /* order the corners around the middle of the face */
        for (l = 0; l < no; l++) for (m = 0; m < 3; m++) cen[m] += s->p[on[l]][m] / no;
        len = sqrt(cen[0] * cen[0] + cen[1] * cen[1] + cen[2] * cen[2]);
        for (m = 0; m < 3; m++) { n[m] = cen[m] / len; e1[m] = s->p[on[0]][m] - cen[m]; }
        e2[0] = n[1] * e1[2] - n[2] * e1[1]; e2[1] = n[2] * e1[0] - n[0] * e1[2];
        e2[2] = n[0] * e1[1] - n[1] * e1[0];
        for (l = 0; l < no; l++) {
          double d[3];
          for (m = 0; m < 3; m++) d[m] = s->p[on[l]][m] - cen[m];
          ang[l] = atan2(d[0] * e2[0] + d[1] * e2[1] + d[2] * e2[2], d[0] * e1[0] + d[1] * e1[1] + d[2] * e1[2]);
        }
        for (l = 1; l < no; l++)
          for (m = l; m > 0 && ang[m] < ang[m - 1]; m--) {
            double t = ang[m]; int ti = on[m];
            ang[m] = ang[m - 1]; on[m] = on[m - 1]; ang[m - 1] = t; on[m - 1] = ti;
          }
        memcpy(s->face[s->nf], on, sizeof on);
        s->sides[s->nf++] = no;
      }
}

static unsigned shade(unsigned rgb, double f)
{
  unsigned r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
  if (f > 1) f = 1;
  if (f < 0) f = 0;
  return (unsigned)(r * f) << 16 | (unsigned)(g * f) << 8 | (unsigned)(b * f);
}

/* turn into view space (x right, y up, z away) */
static void view(const double *p, double *q)
{
  double x = p[0] * cos(yaw) + p[2] * sin(yaw), z = -p[0] * sin(yaw) + p[2] * cos(yaw);
  q[0] = x;
  q[1] = p[1] * cos(pitch) - z * sin(pitch);
  q[2] = p[1] * sin(pitch) + z * cos(pitch);
}

static void solidview(const struct solid *s, int cx, int cy, double scale)
{
  static const double light[3] = { -0.4, 0.6, -0.69 };
  double v[MAXV][3];
  int sx[MAXV], sy[MAXV], i, j;

  for (i = 0; i < s->nv; i++) {
    double f;
    view(s->p[i], v[i]);
    f = scale * EYE / (EYE + v[i][2]);
    sx[i] = cx + (int)lround(v[i][0] * f);
    sy[i] = cy - (int)lround(v[i][1] * f);
  }
  if (wire) {                    /* far edges first, dimmer */
    int order[72], k;
    for (i = 0; i < s->ne; i++) order[i] = i;
    for (i = 1; i < s->ne; i++)
      for (j = i; j > 0; j--) {
        const int *a = s->edge[order[j]], *b = s->edge[order[j - 1]];
        if (v[a[0]][2] + v[a[1]][2] <= v[b[0]][2] + v[b[1]][2]) break;
        k = order[j]; order[j] = order[j - 1]; order[j - 1] = k;
      }
    for (i = 0; i < s->ne; i++) {
      const int *e = s->edge[order[i]];
      double d = (v[e[0]][2] + v[e[1]][2]) / 2;
      fw_line(sx[e[0]], sy[e[0]], sx[e[1]], sy[e[1]], d < 0 ? 2 : 1, shade(FG, 0.6 - 0.45 * d));
    }
    for (i = 0; i < s->nv; i++) fw_disc(sx[i], sy[i], 3, shade(FG, 0.85 - 0.4 * v[i][2]));
    return;
  }
  for (i = 0; i < s->nf; i++) {
    double cen[3] = { 0, 0, 0 }, n[3], len, dot = 0, lit = 0;
    int xy[16], k = s->sides[i];
    for (j = 0; j < k; j++) { cen[0] += v[s->face[i][j]][0] / k; cen[1] += v[s->face[i][j]][1] / k;
                              cen[2] += v[s->face[i][j]][2] / k; }
    len = sqrt(cen[0] * cen[0] + cen[1] * cen[1] + cen[2] * cen[2]);
    for (j = 0; j < 3; j++) n[j] = cen[j] / len;          /* outward, the solid is round 0 */
    for (j = 0; j < 3; j++) { dot += n[j] * (cen[j] + (j == 2 ? EYE : 0)); lit += n[j] * light[j]; }
    if (dot >= 0) continue;
    for (j = 0; j < k; j++) { xy[2 * j] = sx[s->face[i][j]]; xy[2 * j + 1] = sy[s->face[i][j]]; }
    fw_poly(xy, k, shade(kcol[k], 0.38 + 0.62 * (lit > 0 ? lit : 0)));
    for (j = 0; j < k; j++)
      fw_line(xy[2 * j], xy[2 * j + 1], xy[(2 * j + 2) % (2 * k)], xy[(2 * j + 3) % (2 * k)], 2, BG);
  }
}

static void draw(int w, int h)
{
  const struct solid *s = &sol[which];
  int top = MARGIN + 3 * (FW_CHAR_H + 4), panel = 50 * FW_CHAR_W, aw, ah, x, y, i, k, cnt[9] = { 0 };
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 17: two of the 13 Archimedean solids have 26 faces: the "
          "rhombicuboctahedron and the truncated cuboctahedron", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "arrows: turn   space: the other solid   "
          "tab: wire frame   escape: quit", DIM);

  if (panel > w / 2) panel = w / 2;
  aw = w - 2 * MARGIN - panel;
  ah = h - top - MARGIN - 2 * FW_CHAR_H;
  solidview(s, MARGIN + aw / 2, top + ah / 2, (aw < ah ? aw : ah) / 2.6);

  for (i = 0; i < s->nf; i++) cnt[s->sides[i]]++;
  x = w - MARGIN - panel + 2 * FW_CHAR_W;
  y = top;
  fw_text(x, y, table[4 + which].name, FG);
  snprintf(buf, sizeof buf, "vertex %s, corners at every permutation", table[4 + which].conf);
  fw_text(x, y + FW_CHAR_H + 4, buf, DIM);
  fw_text(x, y + 2 * (FW_CHAR_H + 4), which ? "and sign of (1, 1 + sqrt2, 1 + 2 sqrt2)"
          : "and sign of (1, 1, 1 + sqrt2)", DIM);
  y += 4 * (FW_CHAR_H + 4);
  for (k = 3; k <= 8; k++) {
    if (!cnt[k]) continue;
    fw_fill(x, y, 14, 14, kcol[k]);
    snprintf(buf, sizeof buf, "%2d %s", cnt[k], kname[k]);
    fw_text(x + 22, y + 1, buf, FG);
    y += FW_CHAR_H + 8;
  }
  y += 4;
  for (k = 3, i = x; k <= 8; k++) {
    if (!cnt[k]) continue;
    snprintf(buf, sizeof buf, "%s%d", i == x ? "" : " + ", cnt[k]);
    fw_text(i, y, buf, FG);
    i += (int)strlen(buf) * FW_CHAR_W;
  }
  fw_text(i, y, " =", FG);
  i += 4 * FW_CHAR_W;
  snprintf(buf, sizeof buf, "%d", s->nf);
  fw_fill(i - 3, y - 2, 2 * FW_CHAR_W + 6, FW_CHAR_H + 4, s->nf == 26 ? HOT : GREY);
  fw_text(i, y, buf, s->nf == 26 ? DARK : FG);
  fw_text(i + 3 * FW_CHAR_W, y, " faces", FG);
  y += FW_CHAR_H + 8;
  snprintf(buf, sizeof buf, "V - E + F = %d - %d + %d = %d", s->nv, s->ne, s->nf, s->nv - s->ne + s->nf);
  fw_text(x, y, buf, FG);

  y += 2 * FW_CHAR_H + 6;
  fw_text(x, y, "the 13 Archimedean solids     vertex      F", DIM);
  y += FW_CHAR_H + 6;
  for (i = 0; i < 13 && y < h - MARGIN - 3 * FW_CHAR_H; i++) {
    int hot = table[i].f == 26, cur = i == 4 + which;
    if (cur) fw_frame(x - 3, y - 2, 44 * FW_CHAR_W + 6, FW_CHAR_H + 4, 1, FG);
    fw_text(x, y, table[i].name, hot ? FG : DIM);
    fw_text(x + 30 * FW_CHAR_W, y, table[i].conf, hot ? FG : DIM);
    snprintf(buf, sizeof buf, "%2d", table[i].f);
    if (hot) fw_fill(x + 41 * FW_CHAR_W - 2, y - 1, 2 * FW_CHAR_W + 4, FW_CHAR_H + 2, HOT);
    fw_text(x + 41 * FW_CHAR_W, y, buf, hot ? DARK : DIM);
    y += FW_CHAR_H + 4;
  }
  snprintf(buf, sizeof buf, "%d corners, %d edges: the edges are the closest pairs of corners, "
           "the faces the planes with every corner on one side", s->nv, s->ne);
  fw_text(MARGIN, h - MARGIN - FW_CHAR_H, buf, DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_LEFT: yaw -= 0.15; return 1;
  case FW_RIGHT: yaw += 0.15; return 1;
  case FW_UP: if (pitch < 1.5) pitch += 0.15; return 1;
  case FW_DOWN: if (pitch > -1.5) pitch -= 0.15; return 1;
  case FW_SPACE: which = !which; return 1;
  case FW_TAB: wire = !wire; return 1;
  }
  return 0;
}

int main(int argc, char **argv)
{
  double r2 = sqrt(2);
  (void)argv;
  if (argc > 1) {
    fputs("usage: fact17x\n", stderr);
    return 2;
  }
  build(&sol[0], 1, 1, 1 + r2);
  build(&sol[1], 1, 1 + r2, 1 + 2 * r2);
  if (fw_open("twentysix fact 17: two Archimedean solids with 26 faces", 1000, 640)) {
    fputs("fact17x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
