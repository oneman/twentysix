/* pg26x.c - primegen26x: the 26 variable prime polynomial in an X window.
 *
 *   ./primegen26x [-b bits] [N]          (-b 26 means 2^26 bits)
 *
 * Shows the point that primegen26() builds for N (default 2): each of
 * the 26 variables with its size on a tower scale (one step = one more
 * 2^ in front), the 14 brackets, and the polynomial's value there.
 *
 *   left / right    N - 1, N + 1          n   the next prime
 *   up / down       pick a variable       space  sweep N upwards
 *   + / -           change it by 1        0   undo the change
 *   r               the polynomial at 20000 random points
 *   click a cell    go to that N          q / escape   quit
 *
 * Changing a variable shows which brackets stop being 0: one bracket
 * that is not 0 is enough to make the value 0 or negative.
 */
#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <xcb/xcb.h>

#include "primegen26.h"

#define MARGIN 12
#define CHAR_W 6     /* the "fixed" core font */
#define CHAR_H 13
#define ROW 17
#define BAR 220      /* width of the tower scale */
#define TOWER 8      /* tower levels on the scale */
#define MAXN 400

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347,
       GOOD = 0x6fdc6f, MODC = 0x7fb4ff, BAD = 0xff6b6b, SEL = 0x262b33,
       GRIDC = 0x2a2f37, COMP = 0x5a2a2a };

static const char *eqtext[PG26_EQS] = {
  "wz + h + j - q",
  "(gk + 2g + k + 1)(h + j) + h - z",
  "2n + p + q + z - e",
  "16(k+1)^3 (k+2) (n+1)^2 + 1 - f^2",
  "e^3 (e+2) (a+1)^2 + 1 - o^2",
  "(a^2-1) y^2 + 1 - x^2",
  "16 r^2 y^4 (a^2-1) + 1 - u^2",
  "((a+u^2(u^2-a))^2-1)(n+4dy)^2+1-(x+cu)^2",
  "n + l + v - y",
  "(a^2-1) l^2 + 1 - m^2",
  "ai + k + 1 - l - i",
  "p + l(a-n-1) + b(2an+2a-n^2-2n-2) - m",
  "q + y(a-p-1) + s(2ap+2a-p^2-2p-2) - x",
  "z + pl(a-p) + t(2ap-p^2-1) - pm",
};

static struct {
  xcb_connection_t *c;
  xcb_screen_t *scr;
  xcb_window_t win;
  xcb_pixmap_t pix;
  xcb_gcontext_t gc;
  xcb_font_t font;
  xcb_atom_t wm_delete;
  int w, h, pw, ph;
} X;

/* what is on show */
static struct {
  unsigned long N, limit, maxN;
  pg26_t w;
  mpz_t value;
  int r;                    /* primegen26's answer for N */
  double secs;
  signed char seen[MAXN + 1];   /* 1 prime, 0 composite, -1 unknown */
  int sel, delta;           /* the changed variable and by how much */
  int broken[PG26_EQS];     /* brackets the change makes nonzero */
  int pexact;               /* the changed value is known exactly */
  mpz_t pvalue;
  int sweep;
  char randline[2][120];
  char wilson[200];
} S;

/* ------------------------------------------------------------------ */
/* drawing primitives                                                   */

static void color(unsigned rgb)
{
  uint32_t v = rgb;
  xcb_change_gc(X.c, X.gc, XCB_GC_FOREGROUND, &v);
}

static void fill(int x, int y, int w, int h, unsigned rgb)
{
  xcb_rectangle_t r = { x, y, w, h };
  color(rgb);
  xcb_poly_fill_rectangle(X.c, X.pix, X.gc, 1, &r);
}

static void frame(int x, int y, int w, int h, unsigned rgb)
{
  xcb_rectangle_t r = { x, y, w, h };
  color(rgb);
  xcb_poly_rectangle(X.c, X.pix, X.gc, 1, &r);
}

static int text(int x, int y, const char *s, unsigned rgb)
{
  size_t n = strlen(s);
  while (n) {
    size_t k = n > 255 ? 255 : n;
    color(rgb);
    xcb_image_text_8(X.c, k, X.pix, X.gc, x, y + CHAR_H - 3, s);
    s += k;
    x += k * CHAR_W;
    n -= k;
  }
  return x;
}

static int textf(int x, int y, unsigned rgb, const char *fmt, ...)
{
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  return text(x, y, buf, rgb);
}

/* ------------------------------------------------------------------ */
/* the model                                                            */

static double now(void)
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void perturb(void);

static void compute(unsigned long N)
{
  double t0 = now();
  mpz_t f, g1;

  S.N = N;
  S.r = primegen26(S.value, N - 2, S.limit, &S.w);
  S.secs = now() - t0;
  if (N <= MAXN && S.r >= 0)
    S.seen[N] = S.r == 1;
  S.delta = 0;
  perturb();

  mpz_inits(f, g1, NULL);
  mpz_fac_ui(f, N - 1);
  if (S.r == -1)
    snprintf(S.wilson, sizeof S.wilson, "too big: z = p^(K+1) would pass "
             "the limit of %lu bits (-b)", S.limit);
  else if (mpz_sizeinbase(f, 10) < 60) {
    mpz_add_ui(f, f, 1);
    if (S.w.prime) {
      mpz_divexact_ui(g1, f, N);
      gmp_snprintf(S.wilson, sizeof S.wilson, "Wilson: %lu! + 1 = %Zd = "
                   "%lu x %Zd, so g = %Zd", N - 1, f, N, g1, S.w.v['g' - 'a']);
    } else
      gmp_snprintf(S.wilson, sizeof S.wilson, "Wilson: %lu! + 1 = %Zd leaves "
                   "%lu when divided by %lu: no g makes B2 zero", N - 1, f,
                   mpz_fdiv_ui(f, N), N);
  } else
    snprintf(S.wilson, sizeof S.wilson, "Wilson: %lu! + 1 is %sdivisible by "
             "%lu%s", N - 1, S.w.prime ? "" : "not ", N,
             S.w.prime ? ": g = (" "(N-1)! + 1) / N - 1" :
             ": no g makes B2 zero");
  mpz_clears(f, g1, NULL);
}

/* which brackets stop being zero when variable sel changes by delta */
static void perturb(void)
{
  pg26_t *w = &S.w;
  mpz_t v[PG26_VARS], br[PG26_EQS], sum, Mz;
  int i, m, sel = S.sel;

  memset(S.broken, 0, sizeof S.broken);
  S.pexact = 0;
  if (!w->built || !S.delta)
    return;
  for (i = 0; i < PG26_VARS; i++)
    mpz_init(v[i]);
  for (i = 0; i < PG26_EQS; i++)
    mpz_init(br[i]);
  mpz_inits(sum, Mz, NULL);

  /* the exact brackets, with the exact values */
  for (i = 0; i < PG26_VARS; i++)
    mpz_set(v[i], w->v[i]);
  if (w->known[sel] == PG26_EXACT) {
    if (S.delta < 0)
      mpz_sub_ui(v[sel], v[sel], -S.delta);
    else
      mpz_add_ui(v[sel], v[sel], S.delta);
  }
  pg26_brackets(br, v, NULL);
  mpz_set_ui(sum, 1);
  S.pexact = 1;
  for (i = 0; i < PG26_EQS; i++)
    if (w->eq[i] == PG26_EXACT) {
      S.broken[i] = mpz_sgn(br[i]) != 0;
      mpz_submul(sum, br[i], br[i]);
    } else if (pg26_uses[i] >> sel & 1)
      S.pexact = 0;
  if (S.pexact) {
    mpz_add_ui(S.pvalue, v['k' - 'a'], 2);
    mpz_mul(S.pvalue, S.pvalue, sum);
  }

  /* the others, modulo each check prime */
  for (m = 0; m < w->nmod; m++) {
    mpz_import(Mz, 1, 1, sizeof w->mod[m], 0, 0, &w->mod[m]);
    for (i = 0; i < PG26_VARS; i++)
      mpz_import(v[i], 1, 1, sizeof w->res[m][i], 0, 0, &w->res[m][i]);
    if (S.delta < 0)
      mpz_sub_ui(v[sel], v[sel], -S.delta);
    else
      mpz_add_ui(v[sel], v[sel], S.delta);
    mpz_mod(v[sel], v[sel], Mz);
    pg26_brackets(br, v, Mz);
    for (i = 0; i < PG26_EQS; i++)
      if (w->eq[i] == PG26_MOD && mpz_sgn(br[i]))
        S.broken[i] = 1;
  }

  for (i = 0; i < PG26_VARS; i++)
    mpz_clear(v[i]);
  for (i = 0; i < PG26_EQS; i++)
    mpz_clear(br[i]);
  mpz_clears(sum, Mz, NULL);
}

/* the polynomial at random points: how rare is a positive value? */
static void randomly(unsigned long count, unsigned long max)
{
  static gmp_randstate_t rs;
  static int seeded;
  mpz_t v[PG26_VARS], val, best;
  unsigned long c, pos = 0, zero = 0;
  char buf[80];
  int i;

  if (!seeded) {
    gmp_randinit_default(rs);
    gmp_randseed_ui(rs, (unsigned long)time(NULL));
    seeded = 1;
  }
  for (i = 0; i < PG26_VARS; i++)
    mpz_init(v[i]);
  mpz_inits(val, best, NULL);
  for (c = 0; c < count; c++) {
    for (i = 0; i < PG26_VARS; i++)
      mpz_set_ui(v[i], gmp_urandomm_ui(rs, max + 1));
    pg26_eval(val, v, NULL);
    if (c == 0 || mpz_cmp(val, best) > 0)
      mpz_set(best, val);
    pos += mpz_sgn(val) > 0;
    zero += !mpz_sgn(val);
  }
  pg26_mpz_str(buf, sizeof buf, best, 30);
  snprintf(S.randline[0], sizeof S.randline[0], "%lu random points, a..z "
           "in 0..%lu: %lu positive, %lu zero, %lu negative", count, max,
           pos, zero, count - pos - zero);
  snprintf(S.randline[1], sizeof S.randline[1], "the largest value was %s",
           buf);
  for (i = 0; i < PG26_VARS; i++)
    mpz_clear(v[i]);
  mpz_clears(val, best, NULL);
}

/* ------------------------------------------------------------------ */
/* the picture                                                          */

static int strip_x0, strip_y0, strip_cw, strip_ch, strip_cols;

static void draw(void)
{
  pg26_t *w = &S.w;
  char buf[200], sz[64];
  int i, x, y, x0, bx;

  fill(0, 0, X.w, X.h, BG);

  /* title */
  y = MARGIN;
  x = text(MARGIN, y, "primegen26", HOT);
  x = textf(x + 2 * CHAR_W, y, FG, "N = %lu  (k = %lu)", S.N, S.N - 2);
  if (S.r == -1)
    x = text(x + 2 * CHAR_W, y, "too big to build", BAD);
  else {
    x = text(x + 2 * CHAR_W, y, S.w.prime ? "prime" : "composite",
             S.w.prime ? GOOD : BAD);
    pg26_mpz_str(buf, sizeof buf, S.value, 40);
    x = textf(x + 2 * CHAR_W, y, FG, "P = %s", buf);
    textf(x + 2 * CHAR_W, y, DIM, "(%.2fs)", S.secs);
  }
  y += ROW;
  text(MARGIN, y, S.wilson, DIM);
  y += ROW + 6;

  /* the 26 variables on the tower scale */
  x0 = MARGIN;
  bx = x0 + 3 * CHAR_W;
  for (i = 0; i <= TOWER; i++) {
    int tx = bx + i * BAR / TOWER;
    fill(tx, y + ROW - 2, 1, PG26_VARS * ROW + 2, GRIDC);
  }
  text(bx, y, "size: one gridline per 2^ (2, 4, 16, 65536, 2^65536, ...)",
       DIM);
  y += ROW;
  for (i = 0; i < PG26_VARS; i++) {
    int ry = y + i * ROW, len;
    unsigned col = w->known[i] == PG26_EXACT ? GOOD :
                   w->known[i] == PG26_MOD ? MODC : DIM;
    double hgt = pg26_size_height(w->size[i]);

    if (i == S.sel)
      fill(x0 - 4, ry - 2, X.w / 2 + 40, ROW, SEL);
    textf(x0, ry, i == S.sel ? HOT : FG, "%c", 'a' + i);
    len = (int)(hgt / TOWER * BAR + 0.5);
    if (len > BAR)
      len = BAR;
    if (w->built)
      fill(bx, ry + 2, len > 1 ? len : 1, ROW - 6, col);
    x = bx + BAR + 2 * CHAR_W;
    if (!w->built)
      continue;
    if (w->known[i] == PG26_EXACT) {
      pg26_mpz_str(buf, sizeof buf, w->v[i], 34);
      text(x, ry, buf, FG);
    } else {
      pg26_size_str(sz, sizeof sz, w->size[i]);
      textf(x, ry, FG, "~ %s", sz);
      textf(x + 24 * CHAR_W, ry, DIM, "%llu mod M1",
            (unsigned long long)w->res[0][i]);
    }
    if (i == S.sel && S.delta)
      textf(x0 + X.w / 2 + 2, ry, HOT, "%+d", S.delta);
  }
  y += PG26_VARS * ROW + 6;

  /* the 14 brackets */
  {
    int ex = X.w / 2 + 60, ey = MARGIN + 2 * ROW + 6;
    text(ex, ey, "brackets  (P = (k+2)(1 - B1^2 - ... - B14^2))", DIM);
    ey += ROW;
    for (i = 0; i < PG26_EQS; i++, ey += ROW) {
      unsigned col;
      const char *st;
      if (!w->built) {
        col = DIM, st = "";
      } else if (S.delta && S.broken[i]) {
        col = BAD, st = "not 0";
      } else if (w->eq[i] == PG26_EXACT) {
        col = w->eqzero[i] ? GOOD : BAD;
        if (w->eqzero[i])
          st = "= 0";
        else {
          pg26_mpz_str(buf, sizeof buf, w->br[i], 12);
          st = buf;
        }
      } else {
        col = w->eqzero[i] ? MODC : BAD;
        st = w->eqzero[i] ? "0 mod M" : "not 0 mod M";
      }
      textf(ex, ey, FG, "B%-2d", i + 1);
      text(ex + 4 * CHAR_W, ey, eqtext[i],
           S.delta && pg26_uses[i] >> S.sel & 1 ? HOT : FG);
      text(ex + 47 * CHAR_W, ey, st, col);
    }
    ey += 6;
    text(ex, ey, "green: exact   blue: modulo 4 random 62 bit primes",
         DIM);
    ey += ROW;
    if (w->built && w->nmod)
      textf(ex, ey, DIM, "M1 = %llu", (unsigned long long)w->mod[0]);
    ey += ROW + 6;
    if (S.delta && w->built) {
      int nb = 0;
      for (i = 0; i < PG26_EQS; i++)
        nb += S.broken[i];
      textf(ex, ey, HOT, "%c changed by %+d: %d bracket%s no longer 0", 'a' +
            S.sel, S.delta, nb, nb == 1 ? "" : "s");
      ey += ROW;
      if (S.pexact) {
        pg26_mpz_str(buf, sizeof buf, S.pvalue, 30);
        textf(ex, ey, nb ? BAD : GOOD, "P = %s", buf);
      } else if (nb)
        text(ex, ey, "so P <= 0: not a prime", BAD);
    } else if (w->built) {
      text(ex, ey, "up/down picks a variable, +/- changes it", DIM);
    }
    ey += 2 * ROW;
    if (S.randline[0][0]) {
      text(ex, ey, S.randline[0], FG);
      text(ex, ey + ROW, S.randline[1], FG);
    }
  }

  /* every N seen so far */
  y += 4;
  strip_x0 = MARGIN;
  strip_y0 = y + ROW;
  strip_cols = (X.w - 2 * MARGIN) / 7;
  strip_cw = 7;
  strip_ch = 9;
  textf(MARGIN, y, DIM, "N = 2..%lu  (green prime, red composite, gray "
        "not yet built; click to go there)", S.maxN);
  for (i = 2; i <= (int)S.maxN; i++) {
    int c = (i - 2) % strip_cols, r = (i - 2) / strip_cols;
    int cx = strip_x0 + c * strip_cw, cy = strip_y0 + r * (strip_ch + 2);
    unsigned col = S.seen[i] == 1 ? GOOD : S.seen[i] == 0 ? COMP : GRIDC;
    fill(cx, cy, strip_cw - 1, strip_ch, col);
    if ((unsigned long)i == S.N)
      frame(cx - 1, cy - 1, strip_cw, strip_ch + 1, HOT);
  }
  y = strip_y0 + ((S.maxN - 2) / strip_cols + 1) * (strip_ch + 2) + 6;
  {
    int n = 0;
    x = MARGIN;
    x = text(x, y, "primes made: ", DIM);
    for (i = 2; i <= (int)S.maxN; i++)
      if (S.seen[i] == 1) {
        if (x > X.w - 6 * CHAR_W) {
          text(x, y, "...", DIM);
          break;
        }
        x = textf(x, y, GOOD, "%d ", i);
        n++;
      }
  }
  y += ROW + 4;
  text(MARGIN, y, S.sweep ? "sweeping (space stops)" :
       "left/right N   n next prime   space sweep   r random points   "
       "0 undo   q quit", S.sweep ? HOT : DIM);

  xcb_copy_area(X.c, X.pix, X.win, X.gc, 0, 0, 0, 0, X.w, X.h);
  xcb_flush(X.c);
}

/* ------------------------------------------------------------------ */
/* X setup and the event loop                                           */

static xcb_atom_t atom(const char *name)
{
  xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(
      X.c, xcb_intern_atom(X.c, 0, strlen(name), name), NULL);
  xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
  free(r);
  return a;
}

static void resize_pixmap(void)
{
  if (X.pix && X.pw >= X.w && X.ph >= X.h)
    return;
  if (X.pix)
    xcb_free_pixmap(X.c, X.pix);
  X.pw = X.w;
  X.ph = X.h;
  X.pix = xcb_generate_id(X.c);
  xcb_create_pixmap(X.c, X.scr->root_depth, X.pix, X.win, X.pw, X.ph);
}

static int open_window(void)
{
  uint32_t v[2];
  xcb_atom_t proto;
  const char *title = "primegen26";

  X.c = xcb_connect(NULL, NULL);
  if (xcb_connection_has_error(X.c)) {
    xcb_disconnect(X.c);
    return -1;
  }
  X.scr = xcb_setup_roots_iterator(xcb_get_setup(X.c)).data;
  X.w = 1160;
  X.h = 620;

  X.win = xcb_generate_id(X.c);
  v[0] = BG;
  v[1] = XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_KEY_PRESS |
         XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_STRUCTURE_NOTIFY;
  xcb_create_window(X.c, XCB_COPY_FROM_PARENT, X.win, X.scr->root, 0, 0,
                    X.w, X.h, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                    X.scr->root_visual, XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK,
                    v);
  xcb_change_property(X.c, XCB_PROP_MODE_REPLACE, X.win, XCB_ATOM_WM_NAME,
                      XCB_ATOM_STRING, 8, strlen(title), title);
  proto = atom("WM_PROTOCOLS");
  X.wm_delete = atom("WM_DELETE_WINDOW");
  xcb_change_property(X.c, XCB_PROP_MODE_REPLACE, X.win, proto,
                      XCB_ATOM_ATOM, 32, 1, &X.wm_delete);

  X.font = xcb_generate_id(X.c);
  xcb_open_font(X.c, X.font, 5, "fixed");
  X.gc = xcb_generate_id(X.c);
  {
    uint32_t gv[3] = { FG, BG, X.font };
    xcb_create_gc(X.c, X.gc, X.win, XCB_GC_FOREGROUND | XCB_GC_BACKGROUND |
                  XCB_GC_FONT, gv);
  }
  resize_pixmap();
  xcb_map_window(X.c, X.win);
  xcb_flush(X.c);
  return 0;
}

static void go(unsigned long N)
{
  if (N < 2 || N > S.maxN)
    return;
  compute(N);
}

/* evdev key codes (the X keycode less 8) */
enum { K_ESC = 1, K_0 = 11, K_MINUS = 12, K_EQUAL = 13, K_Q = 16, K_R = 19,
       K_N = 49, K_SPACE = 57, K_KPMINUS = 74, K_KPPLUS = 78, K_UP = 103,
       K_LEFT = 105, K_RIGHT = 106, K_DOWN = 108 };

static void change(int d)
{
  pg26_t *w = &S.w;
  long nd = S.delta + d;

  /* exact values must stay nonnegative; the others are huge */
  if (w->known[S.sel] == PG26_EXACT && nd < 0 &&
      mpz_cmp_ui(w->v[S.sel], (unsigned long)-nd) < 0)
    return;
  S.delta = (int)nd;
  perturb();
}

int main(int argc, char **argv)
{
  unsigned long N = 2;
  int i, quit = 0, dirty = 1;

  S.limit = 1ul << 26;
  for (i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-b") && i + 1 < argc) {
      const char *b = argv[++i];
      S.limit = strtoul(b + 2 * !strncmp(b, "2^", 2), NULL, 10);
    }
    else if (argv[i][0] >= '0' && argv[i][0] <= '9')
      N = strtoul(argv[i], NULL, 10);
    else {
      fprintf(stderr, "usage: primegen26x [-b bits] [N]\n");
      return 2;
    }
  }
  if (S.limit < 64)
    S.limit = 1ul << S.limit;       /* -b 26 or -b 2^26 means 2^26 bits */

  pg26_init(&S.w);
  mpz_inits(S.value, S.pvalue, NULL);
  memset(S.seen, -1, sizeof S.seen);
  /* the largest N whose z fits: try upwards with a cheap probe */
  for (S.maxN = 2; S.maxN < MAXN; S.maxN++) {
    double K = S.maxN, bits = K * (K + 1) * (2 * K - 1) * (log2l(4 * K));
    if (bits > S.limit * 0.95)
      break;
  }
  if (N > S.maxN)
    N = S.maxN;
  if (N < 2)
    N = 2;

  if (open_window() < 0) {
    fprintf(stderr, "primegen26x: cannot open the X display\n");
    return 1;
  }
  compute(N);

  while (!quit) {
    xcb_generic_event_t *ev;
    struct pollfd pfd;

    while ((ev = xcb_poll_for_event(X.c))) {
      switch (ev->response_type & 0x7f) {
      case XCB_EXPOSE:
        dirty = 1;
        break;
      case XCB_CONFIGURE_NOTIFY: {
        xcb_configure_notify_event_t *ce = (void *)ev;
        if (ce->width != X.w || ce->height != X.h) {
          X.w = ce->width;
          X.h = ce->height;
          resize_pixmap();
          dirty = 1;
        }
        break;
      }
      case XCB_CLIENT_MESSAGE:
        if (((xcb_client_message_event_t *)ev)->data.data32[0] ==
            X.wm_delete)
          quit = 1;
        break;
      case XCB_BUTTON_PRESS: {
        xcb_button_press_event_t *be = (void *)ev;
        int c = (be->event_x - strip_x0) / strip_cw;
        int r = (be->event_y - strip_y0) / (strip_ch + 2);
        if (be->event_x >= strip_x0 && be->event_y >= strip_y0 &&
            c < strip_cols) {
          S.sweep = 0;
          go(2 + r * strip_cols + c);
          dirty = 1;
        }
        break;
      }
      case XCB_KEY_PRESS: {
        xcb_key_press_event_t *ke = (void *)ev;
        int key = ke->detail - 8;
        int shift = !!(ke->state & XCB_MOD_MASK_SHIFT);

        dirty = 1;
        switch (key) {
        case K_ESC: case K_Q: quit = 1; break;
        case K_LEFT: S.sweep = 0; go(S.N - 1); break;
        case K_RIGHT: S.sweep = 0; go(S.N + 1); break;
        case K_UP: S.sel = (S.sel + PG26_VARS - 1) % PG26_VARS;
          S.delta = 0; perturb(); break;
        case K_DOWN: S.sel = (S.sel + 1) % PG26_VARS;
          S.delta = 0; perturb(); break;
        case K_EQUAL: case K_KPPLUS: change(1); break;
        case K_MINUS: case K_KPMINUS: change(-1); break;
        case K_0: S.delta = 0; perturb(); break;
        case K_SPACE: S.sweep = !S.sweep; break;
        case K_R: randomly(20000, shift ? 2 : 25); break;
        case K_N: {
          unsigned long n = S.N;
          S.sweep = 0;
          while (++n <= S.maxN) {
            go(n);
            draw();
            if (S.r == 1)
              break;
          }
          break;
        }
        default: dirty = 0;
        }
        break;
      }
      }
      free(ev);
    }
    if (xcb_connection_has_error(X.c))
      break;
    if (S.sweep) {
      if (S.N < S.maxN)
        go(S.N + 1);
      else
        S.sweep = 0;
      dirty = 1;
    }
    if (dirty) {
      draw();
      dirty = 0;
    }
    pfd.fd = xcb_get_file_descriptor(X.c);
    pfd.events = POLLIN;
    pfd.revents = 0;
    poll(&pfd, 1, S.sweep ? 0 : 100);
  }

  pg26_clear(&S.w);
  mpz_clears(S.value, S.pvalue, NULL);
  xcb_disconnect(X.c);
  return 0;
}
