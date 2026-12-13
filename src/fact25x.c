/* fact25x.c - fact 25 of doc/facts.txt, in an X window.
 *
 *   Seismometers all over the world record a steady pulse with a period
 *   of 26 seconds.
 *
 *   ./fact25x       top, a seismogram-style trace of a SYNTHETIC test
 *                   signal (a 26 s sine in pseudo-random noise twice as
 *                   strong; not real data) with ticks every 26 s and the
 *                   hidden sine drawn faintly; below, its spectrum by a
 *                   discrete Fourier transform of 3000 s, where the peak
 *                   at 1/26 Hz = 38.46 mHz stands out of the noise
 *   ./fact25x N     the same test with a period of N seconds (5 to 200)
 *
 * Source for the pulse: Universitaet Hamburg news, 11 July 2023 (see
 * fact25.c). Left and right (or - and +) change the test period by 1 s;
 * escape or q quits.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "factwin.h"

#define MARGIN 16
#define NS 3000
#define PI 3.14159265358979323846

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, GRID = 0x2a2e36,
       HOT = 0xffb347, DARK = 0x14161a, GREENFG = 0x6fdc6f, BLUE = 0x2f4f7f,
       BLUEFG = 0x7fb4ff, RED = 0x7f2f2f, REDFG = 0xffb0b0 };

static int period = 26;
static double sig[NS], amp[NS / 2 + 1];
static int pk;

static void compute(void)
{
  unsigned long long s = 2026;
  int i, k;
  for (i = 0; i < NS; i++) {
    double n = 0;
    for (k = 0; k < 4; k++) {
      s = s * 6364136223846793005ULL + 1442695040888963407ULL;
      n += (double)(s >> 11) / 9007199254740992.0 * 2 - 1;
    }
    sig[i] = sin(2 * PI * i / period) + 2 * n / sqrt(4 / 3.0);
  }
  for (k = 0; k <= NS / 2; k++) {
    double re = 0, im = 0;
    for (i = 0; i < NS; i++) {
      double a = 2 * PI * (double)k * i / NS;
      re += sig[i] * cos(a);
      im -= sig[i] * sin(a);
    }
    amp[k] = 2 * sqrt(re * re + im * im) / NS;
  }
  pk = 4;
  for (k = 4; k < NS / 2; k++) if (amp[k] > amp[pk]) pk = k;
}

static void tag(int x, int y, const char *s, unsigned bg, unsigned fg)
{
  fw_fill(x - 4, y - 3, (int)strlen(s) * FW_CHAR_W + 8, FW_CHAR_H + 6, bg);
  fw_text(x, y, s, fg);
}

static void trace(int x, int y, int w, int h)
{
  int dur = 12 * period, i, t, lx = 0, ly = 0, mid = y + h / 2;
  double ys = h / 2.0 / 7;          /* +-7 fills the panel */
  char buf[80];
  if (dur < 120) dur = 120;
  if (dur > NS) dur = NS;
  fw_frame(x, y, w, h, 1, GRID);
  fw_line(x, mid, x + w, mid, 1, GRID);
  for (t = period; t < dur; t += period) {
    int tx = x + (int)((double)t / dur * w);
    fw_line(tx, y, tx, y + 8, 2, period == 26 ? HOT : BLUEFG);
    fw_line(tx, y + h - 8, tx, y + h, 2, period == 26 ? HOT : BLUEFG);
  }
  for (t = 0; t <= dur; t += dur > 600 ? 120 : 60) {
    snprintf(buf, sizeof buf, "%d s", t);
    fw_text(x + (int)((double)t / dur * w) - (t ? (int)strlen(buf) * FW_CHAR_W / 2 : 0),
            y + h + 4, buf, DIM);
  }
  /* the hidden sine, faint, then the noisy trace */
  for (i = 0; i <= w; i++) {
    double tt = (double)i / w * dur;
    int yy = mid - (int)(sin(2 * PI * tt / period) * ys);
    if (i) fw_line(x + i - 1, ly, x + i, yy, 3, BLUE);
    ly = yy;
  }
  for (i = 0; i < dur; i++) {
    int tx = x + (int)((double)i / dur * w), ty = mid - (int)(sig[i] * ys);
    if (ty < y + 1) ty = y + 1;
    if (ty > y + h - 1) ty = y + h - 1;
    if (i) fw_line(lx, ly, tx, ty, 1, FG);
    lx = tx; ly = ty;
  }
  snprintf(buf, sizeof buf, "ticks every %d s", period);
  fw_text(x + w - (int)strlen(buf) * FW_CHAR_W - 6, y + 12, buf, period == 26 ? HOT : BLUEFG);
  fw_text(x + 6, y + h - FW_CHAR_H - 10, "blue: the hidden sine   white: sine + noise",
          DIM);
}

static void spectrum(int x, int y, int w, int h)
{
  double fmax = 1000.0 / period * 1.3, amax = amp[pk] * 1.15, med;
  int kmax, k, lx = 0, ly = 0, px, py, f;
  char buf[120];
  static double t[NS / 2 + 1];

  if (fmax < 100) fmax = 100;
  kmax = (int)(fmax / 1000 * NS);
  if (kmax > NS / 2) kmax = NS / 2;
  fw_frame(x, y, w, h, 1, GRID);
  for (f = 0; f <= fmax; f += fmax > 250 ? 50 : fmax > 120 ? 20 : 10) {
    int fx = x + (int)(f / fmax * w);
    fw_line(fx, y + h, fx, y + h + 4, 1, DIM);
    snprintf(buf, sizeof buf, "%d", f);
    fw_text(fx - (int)strlen(buf) * FW_CHAR_W / 2, y + h + 6, buf, DIM);
  }
  fw_text(x + w - 3 * FW_CHAR_W, y + h + 6 + FW_CHAR_H, "mHz", DIM);
  for (k = 0; k <= kmax; k++) {
    int fx = x + (int)(1000.0 * k / NS / fmax * w), fy = y + h - (int)(amp[k] / amax * h);
    if (k) fw_line(lx, ly, fx, fy, k == pk || k - 1 == pk ? 2 : 1,
                   k == pk || k - 1 == pk ? HOT : BLUEFG);
    lx = fx; ly = fy;
  }
  px = x + (int)(1000.0 * pk / NS / fmax * w);
  py = y + h - (int)(amp[pk] / amax * h);
  fw_disc(px, py, 4, HOT);
  snprintf(buf, sizeof buf, "peak: %.2f mHz, a period of %.1f s", 1000.0 * pk / NS,
           (double)NS / pk);
  fw_text(px + 10, py, buf, HOT);
  snprintf(buf, sizeof buf, "1/%d Hz = %.2f mHz", period, 1000.0 / period);
  fw_text(px + 10, py + FW_CHAR_H + 4, buf, period == 26 ? HOT : BLUEFG);
  memcpy(t, amp, sizeof t);
  for (k = 1; k <= NS / 2; k++) {        /* insertion sort is fine once */
    double v = t[k];
    int j = k - 1;
    while (j >= 1 && t[j] > v) { t[j + 1] = t[j]; j--; }
    t[j + 1] = v;
  }
  med = t[1 + NS / 4];
  snprintf(buf, sizeof buf, "%.0f times the median amplitude", amp[pk] / med);
  fw_text(px + 10, py + 2 * (FW_CHAR_H + 4), buf, DIM);
}

static void draw(int w, int h)
{
  int top = MARGIN + 3 * (FW_CHAR_H + 4), cw = w - 2 * MARGIN, avail, th, sh, y;
  char buf[200];

  fw_fill(0, 0, w, h, BG);
  fw_text(MARGIN, MARGIN, "fact 25: seismometers all over the world record a steady pulse "
          "with a period of 26 seconds", FG);
  fw_text(MARGIN, MARGIN + FW_CHAR_H + 4, "a synthetic test of finding a 26 s period in "
          "noise   left/right: test period   escape/q: quit", DIM);

  avail = h - top - MARGIN - 2 * (3 * FW_CHAR_H + 18) - (2 * FW_CHAR_H + 6);
  th = avail * 45 / 100;
  sh = avail - th;
  y = top;
  tag(MARGIN + 4, y, "SYNTHETIC", RED, REDFG);
  snprintf(buf, sizeof buf, "test signal, not real data: a %d s sine + noise of twice its "
           "size, 1 sample/s", period);
  fw_text(MARGIN + 4 + 11 * FW_CHAR_W, y, buf, FG);
  trace(MARGIN, y + FW_CHAR_H + 8, cw, th);
  y += FW_CHAR_H + 8 + th + 2 * FW_CHAR_H + 10;
  snprintf(buf, sizeof buf, "its spectrum: discrete Fourier transform of %d s of it, "
           "amplitude against frequency", NS);
  fw_text(MARGIN + 4, y, buf, FG);
  spectrum(MARGIN, y + FW_CHAR_H + 8, cw, sh);
  y += FW_CHAR_H + 8 + sh + 2 * FW_CHAR_H + 10;
  snprintf(buf, sizeof buf, "the real pulse: 1/26 Hz = %.2f mHz, %.1f cycles an hour, "
           "%.0f a day; heard since the 1960s from the Gulf of Guinea",
           1000.0 / 26, 3600.0 / 26, 86400.0 / 26);
  fw_text(MARGIN, y, buf, HOT);
  fw_text(MARGIN, y + FW_CHAR_H + 6, "a volcanic gas system is the likeliest cause, not yet "
          "confirmed (source: Universitaet Hamburg news, 11 July 2023)", DIM);
}

static int key(int k)
{
  switch (k) {
  case FW_ESCAPE: case FW_Q: return -1;
  case FW_RIGHT: case FW_UP: case FW_EQUAL: case FW_KP_PLUS:
    if (period < 200) { period++; compute(); return 1; }
    return 0;
  case FW_LEFT: case FW_DOWN: case FW_MINUS: case FW_KP_MINUS:
    if (period > 5) { period--; compute(); return 1; }
    return 0;
  }
  return 0;
}

int main(int argc, char **argv)
{
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 5 || v > 200) {
      fputs("usage: fact25x [N]   (N: the test period in seconds, 5 to 200)\n", stderr);
      return 2;
    }
    period = v;
  }
  compute();
  if (fw_open("twentysix fact 25: the 26-second pulse", 1000, 640)) {
    fputs("fact25x: cannot open the X display\n", stderr);
    return 1;
  }
  fw_run(draw, key);
  return 0;
}
