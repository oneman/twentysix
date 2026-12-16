/* pigrid.h - the digits of pi in a grid, for the windows of facts 56 to
 * 58. Include after factwin.h and factx.h.
 *
 * pg_init() works out the first PG_MAX digits into pg[1..PG_MAX], by
 * position: pg[1] is the 3, pg[2] the first digit after the point.
 * pg_draw() draws positions 1 to n in rows of 10, 20, ... (whichever makes
 * the cells biggest), each row labelled with its first position, and
 * pg_cell() gives where a position's cell went.
 */
#ifndef PIGRID_H
#define PIGRID_H

#include "pi.h"

#define PG_MAX 1000

static unsigned char pg[PG_MAX + 1];
static int pg_x, pg_y, pg_cols, pg_cw, pg_ch;

static int pg_init(void) { return pi_digits(pg + 1, PG_MAX); }

/* the top left corner of position k's cell */
static void pg_cell(int k, int *x, int *y)
{
  *x = pg_x + (k - 1) % pg_cols * pg_cw;
  *y = pg_y + (k - 1) / pg_cols * pg_ch;
}

/* positions 1 to n in the box (x, y, w, h); cell k is filled with col[k]
 * (its digit then drawn dark), or left plain if col[k] is 0. Returns the
 * height used. */
static int pg_draw(int x, int y, int w, int h, int n, const unsigned *col)
{
  int lab = 5 * FW_CHAR_W + 6, cols, rows, cw, k, s;
  char buf[16];

  pg_cw = 0;
  for (cols = 10; cols <= 100; cols += 10) {
    rows = (n + cols - 1) / cols;
    cw = (w - lab) / cols;
    if (cw > h / rows * 3 / 4) cw = h / rows * 3 / 4;
    if (cw > pg_cw) { pg_cw = cw; pg_cols = cols; }
  }
  if (pg_cw > 48) pg_cw = 48;
  if (pg_cw < 2) pg_cw = 2;
  pg_ch = pg_cw * 4 / 3;
  pg_x = x + lab;
  pg_y = y;
  rows = (n + pg_cols - 1) / pg_cols;
  s = (pg_cw - 4) / 6;
  if (s > (pg_ch - 4) / 8) s = (pg_ch - 4) / 8;
  for (k = 1; k <= n; k++) {
    int cx, cy;
    unsigned fg = col[k] ? DARK : FG;
    pg_cell(k, &cx, &cy);
    if ((k - 1) % pg_cols == 0 && pg_ch >= FW_CHAR_H - 2) {
      snprintf(buf, sizeof buf, "%d", k);
      fw_text(pg_x - 6 - (int)strlen(buf) * FW_CHAR_W, cy + (pg_ch - FW_CHAR_H) / 2, buf, DIM);
    }
    fw_fill(cx, cy, pg_cw - 1, pg_ch - 1, col[k] ? col[k] : ONE);
    buf[0] = '0' + pg[k];
    buf[1] = 0;
    if (s >= 2) fx_big(cx + (pg_cw - 5 * s) / 2, cy + (pg_ch - 7 * s) / 2, s, buf, fg);
    else if (pg_cw >= FW_CHAR_W + 1 && pg_ch >= FW_CHAR_H - 2)
      fw_text(cx + (pg_cw - FW_CHAR_W) / 2, cy + (pg_ch - FW_CHAR_H) / 2, buf, fg);
    if (k == 1)                          /* the decimal point */
      fw_disc(cx + pg_cw - 1, cy + pg_ch * 5 / 6, pg_cw / 14 + 1, HOT);
  }
  return rows * pg_ch;
}

#endif
