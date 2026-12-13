/* reel.c - a movie of the facts about 26, made by running the window
 * programs (factNNx) and filming them.
 *
 * reel starts each fact's window program in turn on the X display, sizes
 * its window to 1280 x 720 and copies the picture out with xcb. Then it
 * presses the right arrow key in the window a few times, the way a
 * person would, so each fact also shows some of its neighbours: the
 * next prime gap, the next triangle, the next base. Each picture is held
 * a moment, the steps inside a fact cross-fade, and one fact slides
 * into the next. An opening and a closing card are drawn in the 5x5
 * letters of letters.h. The frames are scaled up by whole pixels, so
 * the "fixed" font stays sharp, and piped into ffmpeg.
 *
 *   ./reel                      every factNNx found here, to twentysix.mp4
 *                               in 4K (3840 x 2160, 30 frames a second)
 *   ./reel -o out.mp4 1 26 47   only facts 1, 26 and 47
 *   ./reel -s 1 -o small.mp4    1280 x 720 instead (-s 2 for 2560 x 1440)
 *   ./reel -n 4                 press right 4 times in each fact (default 2)
 *   ./reel -t 0.75              every hold and slide 0.75 times as long
 *   ./reel -o - | ...           raw rgb24 frames to stdout, no ffmpeg
 *   ./reel -p dir               also save every picture as dir/factNN-K.ppm
 *
 * It needs an X display: on a desktop the windows flash past on the
 * screen, and without one tools/movie.sh starts Xvfb and runs reel there.
 * It needs libxcb, and ffmpeg with libx264 to write the MP4.
 */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <xcb/xcb.h>

#include "digits.h"
#include "letters.h"

#define W 1280            /* the size each window is filmed at */
#define H 720
#define NPIX (W * H * 3)
#define MAXFACT 99

#define BG 0x14161a       /* the fact windows' background, from factx.h */
#define FG 0xd8dee9
#define DIM 0x6b7280
#define HOT 0xffb347
#define CELL 0x2a2e36

/* the pacing, in seconds, all scaled by -t */
static double T_FIRST = 3.0;    /* hold a fact's first picture */
static double T_STEP = 1.4;     /* hold each step after it */
static double T_FADE = 0.4;     /* cross-fade between steps */
static double T_SLIDE = 0.7;    /* slide from one fact to the next */
static double T_CARD = 4.5;     /* opening and closing cards */

static xcb_connection_t *X;
static xcb_screen_t *scr;
static FILE *out;
static int scale = 3, fps = 30, steps = 2;
static long frames, total;        /* frames written, and expected (for the bar) */
static unsigned char *up;         /* one scaled frame */

/* ------------------------------------------------------------------ */
/* frames                                                              */

typedef struct { unsigned char p[NPIX]; } pic;

static double now(void)
{
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + t.tv_nsec / 1e9;
}

static void sleepms(int ms)
{
  struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
  nanosleep(&t, NULL);
}

static void fill(pic *f, int x, int y, int w, int h, unsigned rgb)
{
  int i, j;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > W) w = W - x;
  if (y + h > H) h = H - y;
  for (j = y; j < y + h; j++)
    for (i = x; i < x + w; i++) {
      unsigned char *q = f->p + 3 * (j * W + i);
      q[0] = rgb >> 16; q[1] = rgb >> 8 & 255; q[2] = rgb & 255;
    }
}

static unsigned mix(unsigned a, unsigned b, double t)
{
  int r = (int)((a >> 16) * (1 - t) + (b >> 16) * t + 0.5);
  int g = (int)((a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t + 0.5);
  int l = (int)((a & 255) * (1 - t) + (b & 255) * t + 0.5);
  return (unsigned)r << 16 | (unsigned)g << 8 | (unsigned)l;
}

static double ease(double t)
{
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  return t * t * (3 - 2 * t);
}

/* write one frame: a thin bar along the bottom for how far the movie
 * has got, then scaled up by whole pixels */
static void emit(const pic *f)
{
  int x, y, i, j, ow = W * scale, done;
  static pic g;
  memcpy(&g, f, sizeof g);
  done = total ? (int)((double)frames / total * W) : 0;
  for (x = 0; x < W; x++) {
    unsigned char *q = g.p + 3 * ((H - 1) * W + x);
    unsigned c = x < done ? HOT : 0x23262c;
    q[0] = c >> 16; q[1] = c >> 8 & 255; q[2] = c & 255;
  }
  for (y = 0; y < H; y++) {
    unsigned char *row = up + (size_t)y * scale * ow * 3;
    for (x = 0; x < W; x++)
      for (i = 0; i < scale; i++) memcpy(row + 3 * (x * scale + i), g.p + 3 * (y * W + x), 3);
    for (j = 1; j < scale; j++) memcpy(row + (size_t)j * ow * 3, row, (size_t)ow * 3);
  }
  if (fwrite(up, (size_t)ow * H * scale * 3, 1, out) != 1) {
    fprintf(stderr, "reel: could not write a frame\n");
    exit(1);
  }
  frames++;
  if (frames % (fps * 10) == 0) fprintf(stderr, "reel: %ld s written\n", frames / fps);
}

static int nframes(double sec) { int n = (int)(sec * fps + 0.5); return n > 0 ? n : 1; }

static void hold(const pic *f, double sec)
{
  int i, n = nframes(sec);
  for (i = 0; i < n; i++) emit(f);
}

static void fade(const pic *a, const pic *b, double sec)
{
  static pic m;
  int i, k, n = nframes(sec);
  for (i = 1; i <= n; i++) {
    int t = (int)(ease((double)i / (n + 1)) * 256);
    for (k = 0; k < NPIX; k++) m.p[k] = (a->p[k] * (256 - t) + b->p[k] * t) >> 8;
    emit(&m);
  }
}

/* b pushes a off to the left; a dim seam runs between them */
static void slide(const pic *a, const pic *b, double sec)
{
  static pic m;
  int i, y, n = nframes(sec);
  for (i = 1; i <= n; i++) {
    int off = (int)(ease((double)i / (n + 1)) * W);
    for (y = 0; y < H; y++) {
      unsigned char *row = m.p + 3 * y * W;
      memcpy(row, a->p + 3 * (y * W + off), 3 * (W - off));
      memcpy(row + 3 * (W - off), b->p + 3 * y * W, 3 * off);
    }
    if (off > 2 && off < W - 2) fill(&m, W - off - 2, 0, 4, H, HOT);
    emit(&m);
  }
}

/* ------------------------------------------------------------------ */
/* the cards: words in the 5x5 letters, numbers in the 5x7 digits      */

/* one letter (a-z) or digit, each cell a u x u block with a gap */
static int glyph(pic *f, int x, int y, int u, char c, unsigned rgb)
{
  int r, k, gap = u > 4 ? u / 5 : 0;
  if (c >= 'a' && c <= 'z') {
    for (r = 0; r < GRID; r++)
      for (k = 0; k < GRID; k++)
        if (LETTERS[c - 'a'][r][k] == '#') fill(f, x + k * u, y + r * u, u - gap, u - gap, rgb);
    return 5 * u;
  }
  if (c >= '0' && c <= '9') {     /* 7 rows tall: stand on the letters' baseline */
    for (r = 0; r < 7; r++)
      for (k = 0; k < 5; k++)
        if (DIGITS[c - '0'][r] >> (4 - k) & 1) fill(f, x + k * u, y + (r - 2) * u, u - gap, u - gap, rgb);
    return 6 * u;
  }
  return 3 * u;   /* a space */
}

static int textw(const char *s, int u)
{
  int w = 0;
  for (; *s; s++) w += *s >= '0' && *s <= '9' ? 6 * u : *s == ' ' ? 3 * u : 5 * u;
  return w;
}

/* s centred at height y; letter i shows from time i * stagger, fading in */
static void words(pic *f, int y, int u, const char *s, unsigned rgb, double t, double stagger)
{
  int x = (W - textw(s, u)) / 2, i;
  for (i = 0; s[i]; i++) {
    double a = ease((t - i * stagger) / 0.35);
    if (a > 0) glyph(f, x, y, u, s[i], mix(BG, rgb, a));
    x += s[i] >= '0' && s[i] <= '9' ? 6 * u : s[i] == ' ' ? 3 * u : 5 * u;
  }
}

static void say(const char *n, char *buf, size_t len)
{
  static const char *ones[] = { "", "one", "two", "three", "four", "five", "six", "seven",
                                "eight", "nine", "ten", "eleven", "twelve", "thirteen",
                                "fourteen", "fifteen", "sixteen", "seventeen", "eighteen",
                                "nineteen" };
  static const char *tens[] = { "", "", "twenty", "thirty", "forty", "fifty", "sixty",
                                "seventy", "eighty", "ninety" };
  int v = atoi(n);
  if (v < 20) snprintf(buf, len, "%s", ones[v]);
  else snprintf(buf, len, "%s%s%s", tens[v / 10], v % 10 ? " " : "", ones[v % 10]);
}

static void opening(int nfacts, pic *last)
{
  int i, n = nframes(T_CARD);
  char num[8], said[40], line[80];
  snprintf(num, sizeof num, "%d", nfacts);
  say(num, said, sizeof said);
  snprintf(line, sizeof line, "%s facts", said);
  for (i = 0; i < n; i++) {
    double t = (double)i / fps;
    fill(last, 0, 0, W, H, BG);
    words(last, 192, 36, "26", HOT, t, 0.25);
    words(last, 410, 16, "twentysix", FG, t - 0.7, 0.09);
    words(last, 530, 8, line, DIM, t - 1.8, 0.04);
    emit(last);
  }
}

static void closing(const pic *from)
{
  static pic f;
  static const char *az = "abcdefghijklmnopqrstuvwxyz";
  int i, k, n = nframes(T_CARD);
  for (i = 0; i < n; i++) {
    double t = (double)i / fps, dark = ease((t - (T_CARD - 1.0)) / 1.0);
    fill(&f, 0, 0, W, H, BG);
    words(&f, 200, 16, "twentysix", FG, t + 10, 0);
    /* the alphabet, each letter lit in turn */
    for (k = 0; k < 26; k++) {
      double a = ease((t - 0.3 - k * 0.07) / 0.3);
      int x = (W - 26 * 40) / 2 + k * 40;
      glyph(&f, x, 400, 7, az[k], mix(CELL, k == 25 ? HOT : FG, a));
    }
    words(&f, 530, 6, "there is 26 letters in the alphabet", DIM, t - 2.2, 0.02);
    if (dark > 0)
      for (k = 0; k < NPIX; k++) f.p[k] = (unsigned char)(f.p[k] * (1 - dark));
    if (i < nframes(T_SLIDE) && from) {   /* slide in over the last fact */
      static pic m;
      int y, off = (int)(ease((double)(i + 1) / (nframes(T_SLIDE) + 1)) * W);
      for (y = 0; y < H; y++) {
        memcpy(m.p + 3 * y * W, from->p + 3 * (y * W + off), 3 * (W - off));
        memcpy(m.p + 3 * (y * W + W - off), f.p + 3 * y * W, 3 * off);
      }
      emit(&m);
    } else emit(&f);
  }
}

/* ------------------------------------------------------------------ */
/* filming a window                                                    */

static xcb_generic_event_t *wait_event(int ms)
{
  xcb_generic_event_t *ev = xcb_poll_for_event(X);
  struct pollfd p;
  double end = now() + ms / 1000.0;
  while (!ev) {
    int left = (int)((end - now()) * 1000);
    if (left <= 0) return NULL;
    p.fd = xcb_get_file_descriptor(X);
    p.events = POLLIN;
    poll(&p, 1, left);
    ev = xcb_poll_for_event(X);
    if (xcb_connection_has_error(X)) { fprintf(stderr, "reel: lost the X display\n"); exit(1); }
  }
  return ev;
}

/* copy the window's picture; 0 if it could not be read */
static int grab(xcb_window_t win, pic *f)
{
  xcb_get_image_reply_t *r = xcb_get_image_reply(
      X, xcb_get_image(X, XCB_IMAGE_FORMAT_Z_PIXMAP, win, 0, 0, W, H, ~0u), NULL);
  uint32_t *px;
  int i;
  if (!r) return 0;
  if (xcb_get_image_data_length(r) < W * H * 4) { free(r); return 0; }
  px = (uint32_t *)xcb_get_image_data(r);
  for (i = 0; i < W * H; i++) {
    f->p[3 * i] = px[i] >> 16; f->p[3 * i + 1] = px[i] >> 8; f->p[3 * i + 2] = px[i];
  }
  free(r);
  return 1;
}

/* wait until the window stops changing: two grabs 80 ms apart that are
 * the same and not one flat colour; gives up after max seconds */
static int settle(xcb_window_t win, pic *f, double max)
{
  static pic prev;
  double end = now() + max;
  int have = 0;
  while (now() < end) {
    sleepms(80);
    if (!grab(win, f)) continue;
    if (have && !memcmp(prev.p, f->p, NPIX) && memcmp(f->p, f->p + 3, NPIX - 3)) return 1;
    memcpy(&prev, f, sizeof prev);
    have = 1;
  }
  return have;
}

static void press(xcb_window_t win, int keycode)
{
  xcb_key_press_event_t e;
  memset(&e, 0, sizeof e);
  e.response_type = XCB_KEY_PRESS;
  e.detail = keycode;
  e.root = scr->root;
  e.event = win;
  e.same_screen = 1;
  xcb_send_event(X, 0, win, XCB_EVENT_MASK_KEY_PRESS, (const char *)&e);
  xcb_flush(X);
}

/* film fact n: its pictures go in shot[0..], returns how many (0 if the
 * program could not be run) */
static int film(int n, pic *shot, int maxshots)
{
  char path[32];
  pid_t pid;
  xcb_window_t win = 0;
  xcb_generic_event_t *ev;
  int k = 0, i;
  double end;

  snprintf(path, sizeof path, "./fact%02dx", n);
  while ((ev = xcb_poll_for_event(X))) free(ev);   /* old news */
  pid = fork();
  if (pid < 0) return 0;
  if (pid == 0) {
    int null = open("/dev/null", O_WRONLY);
    if (null >= 0) { dup2(null, 1); dup2(null, 2); close(null); }
    execl(path, path, (char *)NULL);
    _exit(127);
  }
  /* the first window to be mapped is the fact's; some work a while first */
  end = now() + 180;
  while (!win && now() < end) {
    if (!(ev = wait_event(500))) {
      if (waitpid(pid, NULL, WNOHANG) == pid) return 0;   /* it quit */
      continue;
    }
    if ((ev->response_type & 0x7f) == XCB_MAP_NOTIFY)
      win = ((xcb_map_notify_event_t *)ev)->window;
    free(ev);
  }
  if (!win) { kill(pid, SIGTERM); waitpid(pid, NULL, 0); return 0; }
  {
    uint32_t v[4] = { 0, 0, W, H };
    xcb_configure_window(X, win, XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
                         XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, v);
    xcb_flush(X);
  }
  if (settle(win, &shot[0], 60)) k = 1;
  for (i = 0; k && i < steps && k < maxshots; i++) {
    press(win, 114);    /* right arrow */
    if (!settle(win, &shot[k], 30)) break;
    if (memcmp(shot[k].p, shot[k - 1].p, NPIX)) k++;   /* a step that changed nothing is left out */
  }
  kill(pid, SIGTERM);
  waitpid(pid, NULL, 0);
  return k;
}

/* ------------------------------------------------------------------ */

static void saveppm(const char *dir, int n, int k, const pic *f)
{
  char path[512];
  FILE *fp;
  snprintf(path, sizeof path, "%s/fact%02d-%d.ppm", dir, n, k);
  if (!(fp = fopen(path, "wb"))) { fprintf(stderr, "reel: cannot write %s\n", path); return; }
  fprintf(fp, "P6\n%d %d\n255\n", W, H);
  fwrite(f->p, NPIX, 1, fp);
  fclose(fp);
}

static void usage(void)
{
  fprintf(stderr, "usage: reel [-o out.mp4] [-s scale] [-n steps] [-t pace] [-r fps] [-p dir] [fact ...]\n");
  exit(2);
}

int main(int argc, char **argv)
{
  const char *name = "twentysix.mp4", *dir = NULL;
  int facts[MAXFACT], nf = 0, i, opt;
  double pace = 1;
  static pic last;
  pic *shots;
  int *count;

  while ((opt = getopt(argc, argv, "o:s:n:t:r:p:")) != -1)
    switch (opt) {
    case 'o': name = optarg; break;
    case 'p': dir = optarg; break;
    case 's': scale = atoi(optarg); if (scale < 1 || scale > 4) usage(); break;
    case 'n': steps = atoi(optarg); if (steps < 0 || steps > 7) usage(); break;
    case 't': pace = atof(optarg); if (pace < 0.1 || pace > 10) usage(); break;
    case 'r': fps = atoi(optarg); if (fps < 1 || fps > 120) usage(); break;
    default: usage();
    }
  T_FIRST *= pace; T_STEP *= pace; T_FADE *= pace; T_SLIDE *= pace; T_CARD *= pace;
  for (i = optind; i < argc && nf < MAXFACT; i++) {
    int n = atoi(argv[i]);
    if (n < 1 || n > MAXFACT) usage();
    facts[nf++] = n;
  }
  if (!nf)   /* every window program that is here */
    for (i = 1; i <= MAXFACT; i++) {
      char path[32];
      snprintf(path, sizeof path, "./fact%02dx", i);
      if (access(path, X_OK) == 0) facts[nf++] = i;
    }
  if (!nf) { fprintf(stderr, "reel: no factNNx programs here (make facts)\n"); return 1; }

  X = xcb_connect(NULL, NULL);
  if (xcb_connection_has_error(X)) { fprintf(stderr, "reel: cannot open the X display\n"); return 1; }
  scr = xcb_setup_roots_iterator(xcb_get_setup(X)).data;
  if (scr->width_in_pixels < W || scr->height_in_pixels < H || scr->root_depth != 24) {
    fprintf(stderr, "reel: the screen must be at least %dx%d at depth 24\n", W, H);
    return 1;
  }
  {
    uint32_t m = XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY;
    xcb_change_window_attributes(X, scr->root, XCB_CW_EVENT_MASK, &m);
    xcb_flush(X);
  }

  up = malloc((size_t)W * H * 3 * scale * scale);
  if (!up) return 1;
  if (!strcmp(name, "-")) out = stdout;
  else {
    char cmd[1024];
    snprintf(cmd, sizeof cmd, "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -r %d -i - "
             "-c:v libx264 -preset medium -crf 18 -tune animation -pix_fmt yuv420p "
             "-movflags +faststart '%s'", W * scale, H * scale, fps, name);
    out = popen(cmd, "w");
    if (!out) { fprintf(stderr, "reel: cannot run ffmpeg\n"); return 1; }
  }
  signal(SIGPIPE, SIG_IGN);
  /* film every fact first, so the bar along the bottom knows the length */
  shots = calloc((size_t)nf * (1 + steps), sizeof *shots);
  count = calloc(nf, sizeof *count);
  if (!shots || !count) { fprintf(stderr, "reel: out of memory\n"); return 1; }
  for (i = 0; i < nf; i++) {
    int k = count[i] = film(facts[i], shots + (size_t)i * (1 + steps), 1 + steps);
    if (!k) fprintf(stderr, "reel: fact %d did not show a window, left out\n", facts[i]);
    else fprintf(stderr, "reel: filmed fact %d, %d picture%s\n", facts[i], k, k == 1 ? "" : "s");
    if (dir) { int j; for (j = 0; j < k; j++) saveppm(dir, facts[i], j, shots + (size_t)i * (1 + steps) + j); }
    total += nframes(T_SLIDE) + nframes(T_FIRST) + (k ? k - 1 : 0) * (nframes(T_FADE) + nframes(T_STEP));
  }
  total += 2 * nframes(T_CARD);

  opening(nf, &last);
  for (i = 0; i < nf; i++) {
    pic *shot = shots + (size_t)i * (1 + steps);
    int k = count[i], j;
    if (!k) continue;
    slide(&last, &shot[0], T_SLIDE);
    hold(&shot[0], T_FIRST);
    for (j = 1; j < k; j++) {
      fade(&shot[j - 1], &shot[j], T_FADE);
      hold(&shot[j], T_STEP);
    }
    memcpy(&last, &shot[k - 1], sizeof last);
  }
  closing(&last);

  xcb_disconnect(X);
  if (out != stdout && pclose(out)) { fprintf(stderr, "reel: ffmpeg failed\n"); return 1; }
  fprintf(stderr, "reel: %ld frames, %.1f s\n", frames, (double)frames / fps);
  return 0;
}
