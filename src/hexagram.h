/* hexagram.h - the magic six-pointed star, shared by fact31 and fact31x.
 *
 * Cells 0-5 are the outer points going round counterclockwise from the
 * top, cells 6-11 the inner crossings, cell 6 + i just counterclockwise
 * of point i. Each of the 6 lines holds 4 cells.
 */
#ifndef HEXAGRAM_H
#define HEXAGRAM_H

static const int LINES[6][4] = {
  { 0, 6, 7, 2 }, { 0, 11, 10, 4 }, { 1, 7, 8, 3 },
  { 1, 6, 11, 5 }, { 2, 8, 9, 4 }, { 3, 9, 10, 5 }
};

/* cell c after rotation by r sixths and an optional mirror */
static int hex_move(int c, int r, int m)
{
  if (c < 6) { if (m) c = (6 - c) % 6; return (c + r) % 6; }
  c -= 6;
  if (m) c = (11 - c) % 6;
  return 6 + (c + r) % 6;
}

static int hex_sol[1000][12], hex_n;
static int hex_cell[12], hex_used[13];

static int hex_ok(int filled, int sum)
{
  int l, i;
  for (l = 0; l < 6; l++) {
    int s = 0, open = 0;
    for (i = 0; i < 4; i++) {
      int c = LINES[l][i];
      if (c < filled) s += hex_cell[c]; else open++;
    }
    if (open == 0 ? s != sum : s + open > sum) return 0;
  }
  return 1;
}

static void hex_search(int filled, int sum)
{
  int v;
  if (filled == 12) {
    if (hex_n < 1000) memcpy(hex_sol[hex_n], hex_cell, sizeof hex_cell);
    hex_n++;
    return;
  }
  for (v = 1; v <= 12; v++) {
    if (hex_used[v]) continue;
    hex_cell[filled] = v; hex_used[v] = 1;
    if (hex_ok(filled + 1, sum)) hex_search(filled + 1, sum);
    hex_used[v] = 0;
  }
}

/* 1 if no turn or mirror of solution s comes before it */
static int hex_first(const int *s)
{
  int r, m, c, t[12];
  for (r = 0; r < 6; r++)
    for (m = 0; m < 2; m++) {
      for (c = 0; c < 12; c++) t[hex_move(c, r, m)] = s[c];
      if (memcmp(t, s, sizeof t) < 0) {
        for (c = 0; c < 12 && t[c] == s[c]; c++) ;
        if (t[c] < s[c]) return 0;
      }
    }
  return 1;
}

#endif
