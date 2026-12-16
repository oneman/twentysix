/* window.c - draw every stage of the pipeline with xcb.
 *
 * Rows from top to bottom: keys, ascii, words (in the 5x5 letters),
 * morse (as bars), nato, drawing (the pen strokes), pixels (rasterised
 * from the strokes), and the text read back. While the morse plays, the
 * letter being sounded is highlighted in every letter row.
 */
#include <ctype.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <xcb/xcb.h>

#include "audio.h"
#include "font.h"
#include "letters.h"
#include "pipeline.h"
#include "table.h"
#include "window.h"

#define MARGIN 12
#define LABEL 72
#define SCALE 2      /* text is the pixel font of font.h, each pixel 2 x 2 */
#define CHAR_W 8     /* the advance of a digit or a space */
#define CHAR_H 14

enum { BG = 0x14161a, FG = 0xd8dee9, DIM = 0x6b7280, HOT = 0xffb347,
       WORD = 0x8fd18f, MORSE = 0x7fb4ff, PEN = 0xe5a0ff, PIX = 0xf0f0f0,
       GOOD = 0x6fdc6f, BAD = 0xff6b6b };

static struct {
  xcb_connection_t *c;
  xcb_window_t win;
  xcb_pixmap_t pix;
  xcb_gcontext_t gc;
  xcb_atom_t wm_delete;
  int w, h, pw, ph;
} X;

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

/* the first n characters of s with their top at y; returns the advance */
static int text(int x, int y, const char *s, size_t n, unsigned rgb)
{
  xcb_rectangle_t r[256];
  const char *rows[GRID];
  int k = 0, x0 = x, first, w, row, c, e;

  y += 2;
  color(rgb);
  for (; n && *s; s++, n--) {
    w = font_glyph((unsigned char)*s, rows, &first);
    for (row = 0; row < GRID; row++)
      for (c = 0; c < w; c = e) {      /* one rectangle per run of pixels */
        if (rows[row][first + c] != '#') { e = c + 1; continue; }
        for (e = c; e < w && rows[row][first + e] == '#'; e++) ;
        if (k == 256) { xcb_poly_fill_rectangle(X.c, X.pix, X.gc, k, r); k = 0; }
        r[k].x = x + c * SCALE; r[k].y = y + row * SCALE;
        r[k].width = (e - c) * SCALE; r[k].height = SCALE;
        k++;
      }
    x += (w ? w + 1 : FONT_SPACE) * SCALE;
  }
  if (k) xcb_poly_fill_rectangle(X.c, X.pix, X.gc, k, r);
  return x - x0;
}

/* the advance of the first n characters of s */
static int textw(const char *s, size_t n) { return SCALE * font_width(s, n); }

/* a row of items that wrap at the window edge */
struct flow { int x, y, top, lineh, gap; };

static void flow_start(struct flow *f, int *y, const char *label, int lineh, int gap)
{
  text(MARGIN, *y, label, strlen(label), DIM);
  f->x = MARGIN + LABEL;
  f->y = f->top = *y;
  f->lineh = lineh;
  f->gap = gap;
}

static void flow_place(struct flow *f, int w, int *x, int *y)
{
  if (f->x + w > X.w - MARGIN && f->x > MARGIN + LABEL) {
    f->x = MARGIN + LABEL;
    f->y += f->lineh + f->gap;
  }
  *x = f->x; *y = f->y;
  f->x += w;
}

static void flow_end(struct flow *f, int *y)
{
  *y = f->y + f->lineh + 14;
}

/* text split into words that wrap */
static void text_row(int *y, const char *label, const char *s, unsigned rgb,
                     int hot)
{
  struct flow f;
  int x, yy, k = 0;

  flow_start(&f, y, label, CHAR_H, 2);
  while (*s) {
    const char *e = s;
    while (*e && *e != ' ') e++;
    if (e > s) {
      int is_slash = e - s == 1 && *s == '/';
      flow_place(&f, textw(s, e - s) + CHAR_W, &x, &yy);
      text(x, yy, s, e - s, !is_slash && k == hot ? HOT : is_slash ? DIM : rgb);
      if (!is_slash) k++;
    }
    s = *e ? e + 1 : e;
  }
  flow_end(&f, y);
}

static void glyph(int x, int y, unsigned bits, int s, unsigned rgb)
{
  int r, c;
  for (r = 0; r < GRID; r++)
    for (c = 0; c < GRID; c++)
      if (bits >> (r * GRID + c) & 1) fill(x + c * s, y + r * s, s - (s > 2), s - (s > 2), rgb);
}

static void strokes(int x, int y, const char *s, int scale, unsigned rgb)
{
  xcb_point_t pt[16];
  int n = 0;
  uint32_t lw[] = { 2, XCB_LINE_STYLE_SOLID, XCB_CAP_STYLE_ROUND, XCB_JOIN_STYLE_ROUND };

  color(rgb);
  xcb_change_gc(X.c, X.gc, XCB_GC_LINE_WIDTH | XCB_GC_LINE_STYLE |
                XCB_GC_CAP_STYLE | XCB_GC_JOIN_STYLE, lw);
  for (;; s++) {
    if (*s >= '0' && *s <= '9' && s[1]) {
      if (n < 16) {
        pt[n].x = x + (s[0] - '0') * scale + scale / 2;
        pt[n].y = y + (s[1] - '0') * scale + scale / 2;
        n++;
      }
      s++;
      continue;
    }
    if (*s == ' ' || !*s) {
      if (n == 1) { pt[1] = pt[0]; pt[1].x++; n = 2; }
      if (n) xcb_poly_line(X.c, XCB_COORD_MODE_ORIGIN, X.pix, X.gc, n, pt);
      n = 0;
      if (!*s) break;
    }
  }
}

/* ------------------------------------------------------------------ */
/* the scene                                                            */

static void draw(const struct pipeline *p, int hot)
{
  struct flow f;
  char hex[4];
  size_t i;
  int y = MARGIN, x, yy, k;
  const int S = 3, G = 5; /* glyph scale; pixel and stroke scale */

  fill(0, 0, X.pw, X.ph, BG);

  text(MARGIN, y, "type to send, return replays the morse, escape quits", 52, DIM);
  y += CHAR_H + 14;

  flow_start(&f, &y, "text", CHAR_H, 2);
  for (i = 0; i < p->ninput; i++) {
    flow_place(&f, textw(p->input + i, 1), &x, &yy);
    text(x, yy, p->input + i, 1, FG);
  }
  flow_place(&f, CHAR_W, &x, &yy);
  fill(x, yy, CHAR_W - 1, CHAR_H, DIM); /* cursor */
  flow_end(&f, &y);

  flow_start(&f, &y, "keys", CHAR_H, 2);
  for (i = 0; i < p->nkeys; i++) {
    flow_place(&f, 3 * CHAR_W, &x, &yy);
    snprintf(hex, sizeof hex, "%02x", p->keys[i]);
    text(x, yy, hex, 2, p->keys[i] & 0x80 ? DIM : FG);
  }
  flow_end(&f, &y);

  flow_start(&f, &y, "ascii", CHAR_H, 2);
  for (i = 0; i < p->nascii; i++) {
    flow_place(&f, 3 * CHAR_W, &x, &yy);
    snprintf(hex, sizeof hex, "%02x", p->ascii[i]);
    text(x, yy, hex, 2, FG);
  }
  flow_end(&f, &y);

  /* words, written in the 5x5 letters themselves */
  flow_start(&f, &y, "words", 5 * S, 4);
  {
    const char *w = p->words;
    k = 0;
    while (*w) {
      const char *e = w;
      while (*e && *e != ' ') e++;
      flow_place(&f, (e - w) * 6 * S + 3 * S, &x, &yy);
      for (; w < e; w++, x += 6 * S, k++)
        glyph(x, yy, glyph_bits(*w - 'a'), S, k == hot ? HOT : WORD);
      if (*w) w++;
    }
  }
  flow_end(&f, &y);

  /* morse as bars: dit one unit, dah three, gaps 1/3/7 */
  flow_start(&f, &y, "morse", 6, 6);
  {
    const char *m = p->morse;
    const int U = 3;
    k = -1;
    while (*m) {
      const char *e = m;
      int w = 0;
      if (*m == ' ' || *m == '/') { m++; continue; }
      while (*e && *e != ' ' && *e != '/') { w += (*e == '.' ? 1 : 3) + 1; e++; }
      k++;
      flow_place(&f, (w + 2) * U, &x, &yy);
      for (; m < e; m++) {
        int len = (*m == '.' ? 1 : 3) * U;
        fill(x, yy, len, 6, k == hot ? HOT : MORSE);
        x += len + U;
      }
      if (*m == ' ' && m[1] == '/') { m += 2; f.x += 4 * U; }
    }
  }
  flow_end(&f, &y);

  text_row(&y, "nato", p->nato, FG, hot);

  /* the drawing instructions, as pen strokes */
  flow_start(&f, &y, "drawing", 5 * G, 6);
  k = 0;
  for (i = 0; i < p->nletters2; i++) {
    if (p->letters2[i] == PL_BREAK) { f.x += 2 * G; continue; }
    flow_place(&f, 6 * G, &x, &yy);
    if (p->letters2[i] < NLETTERS)
      strokes(x, yy, LETTER_TABLE[p->letters2[i]].strokes, G, k == hot ? HOT : PEN);
    k++;
  }
  flow_end(&f, &y);

  flow_start(&f, &y, "pixels", 5 * G, 6);
  k = 0;
  for (i = 0; i < p->nletters3; i++) {
    if (p->letters3[i] == PL_BREAK) { f.x += 2 * G; continue; }
    flow_place(&f, 6 * G, &x, &yy);
    glyph(x, yy, p->pixels[i], G, k == hot ? HOT : PIX);
    k++;
  }
  flow_end(&f, &y);

  text_row(&y, "words", p->words2, FG, -1);
  flow_start(&f, &y, "text", CHAR_H, 2);
  flow_place(&f, 0, &x, &yy);
  text(x, yy, p->output, strlen(p->output), p->ok ? GOOD : BAD);
  flow_end(&f, &y);
  text(MARGIN, y, p->ok ? "same as the input" : "different from the input",
       p->ok ? 17 : 24, p->ok ? GOOD : BAD);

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

static void resize_pixmap(xcb_screen_t *scr)
{
  if (X.pix && X.pw >= X.w && X.ph >= X.h) return;
  if (X.pix) xcb_free_pixmap(X.c, X.pix);
  X.pw = X.w; X.ph = X.h;
  X.pix = xcb_generate_id(X.c);
  xcb_create_pixmap(X.c, scr->root_depth, X.pix, X.win, X.pw, X.ph);
}

static int open_window(void)
{
  xcb_screen_t *scr;
  uint32_t v[2];
  xcb_atom_t proto;
  const char *title = "twentysix telephone";

  X.c = xcb_connect(NULL, NULL);
  if (xcb_connection_has_error(X.c)) { xcb_disconnect(X.c); return -1; }
  scr = xcb_setup_roots_iterator(xcb_get_setup(X.c)).data;
  X.w = 1000; X.h = 720;

  X.win = xcb_generate_id(X.c);
  v[0] = BG;
  v[1] = XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_KEY_PRESS |
         XCB_EVENT_MASK_STRUCTURE_NOTIFY;
  xcb_create_window(X.c, XCB_COPY_FROM_PARENT, X.win, scr->root, 0, 0,
                    X.w, X.h, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                    scr->root_visual, XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK, v);
  xcb_change_property(X.c, XCB_PROP_MODE_REPLACE, X.win, XCB_ATOM_WM_NAME,
                      XCB_ATOM_STRING, 8, strlen(title), title);
  proto = atom("WM_PROTOCOLS");
  X.wm_delete = atom("WM_DELETE_WINDOW");
  xcb_change_property(X.c, XCB_PROP_MODE_REPLACE, X.win, proto,
                      XCB_ATOM_ATOM, 32, 1, &X.wm_delete);

  X.gc = xcb_generate_id(X.c);
  {
    uint32_t gv[2] = { FG, BG };
    xcb_create_gc(X.c, X.gc, X.win, XCB_GC_FOREGROUND | XCB_GC_BACKGROUND, gv);
  }
  resize_pixmap(scr);
  xcb_map_window(X.c, X.win);
  xcb_flush(X.c);
  return 0;
}

/* play the morse for the whole text, or just its last character */
static void play(const struct pipeline *p, int wpm, double freq, int whole)
{
  float *s;
  size_t n;

  if (whole) {
    s = morse_render(p->morse, wpm, freq, &n);
  } else {
    struct pipeline *one = calloc(1, sizeof *one);
    char last[2] = { p->input[p->ninput - 1], 0 };
    if (!one) return;
    pipeline_run(one, last);
    s = morse_render(one->morse, wpm, freq, &n);
    pipeline_free(one);
    free(one);
  }
  audio_play(s, n);
  free(s);
}

int window_run(const char *initial, int wpm, double freq, int audio)
{
  struct pipeline *p = calloc(1, sizeof *p);
  char text[PL_MAX + 1];
  int quit = 0, whole = 0, hot = -1, dirty = 1;
  xcb_screen_t *scr;

  if (!p) return 1;
  if (open_window() < 0) { free(p); return -1; }
  scr = xcb_setup_roots_iterator(xcb_get_setup(X.c)).data;

  snprintf(text, sizeof text, "%s", initial);
  pipeline_run(p, text);
  if (audio && *text) { play(p, wpm, freq, 1); whole = 1; }

  while (!quit) {
    xcb_generic_event_t *ev;
    struct pollfd pfd = { xcb_get_file_descriptor(X.c), POLLIN, 0 };
    int changed = 0;

    while ((ev = xcb_poll_for_event(X.c))) {
      switch (ev->response_type & 0x7f) {
      case XCB_EXPOSE: dirty = 1; break;
      case XCB_CONFIGURE_NOTIFY: {
        xcb_configure_notify_event_t *ce = (void *)ev;
        if (ce->width != X.w || ce->height != X.h) {
          X.w = ce->width; X.h = ce->height;
          resize_pixmap(scr);
          dirty = 1;
        }
        break;
      }
      case XCB_CLIENT_MESSAGE:
        if (((xcb_client_message_event_t *)ev)->data.data32[0] == X.wm_delete) quit = 1;
        break;
      case XCB_KEY_PRESS: {
        xcb_key_press_event_t *ke = (void *)ev;
        unsigned char sc = ke->detail - 8; /* evdev keycode -> set 1 */
        int shift = !!(ke->state & XCB_MOD_MASK_SHIFT), c;
        size_t n = strlen(text);

        if (sc == 0x01) quit = 1;                              /* escape */
        else if (sc == 0x0e) { if (n) text[n - 1] = 0; changed = 1; } /* backspace */
        else if (sc == 0x1c) {                                 /* return */
          if (audio) { play(p, wpm, freq, 1); whole = 1; }
        } else {
          if ((c = ascii_from_scancode(sc, shift)) >= 0) {
            if ((ke->state & XCB_MOD_MASK_LOCK) && isalpha(c)) c ^= 0x20;
            if (n < PL_MAX) { text[n] = c; text[n + 1] = 0; }
            changed = 2;
          }
        }
        break;
      }
      }
      free(ev);
    }
    if (xcb_connection_has_error(X.c)) break;
    if (changed) {
      pipeline_free(p);
      pipeline_run(p, text);
      if (audio && changed == 2) { play(p, wpm, freq, 0); whole = 0; }
      dirty = 1;
    }
    {
      int h = -1;
      if (audio && whole && audio_busy())
        h = (int)morse_letter_at(p->morse, wpm, audio_position()) - 1;
      if (h != hot) { hot = h; dirty = 1; }
    }
    if (dirty) { draw(p, hot); dirty = 0; }
    poll(&pfd, 1, 30);
  }

  pipeline_free(p);
  free(p);
  xcb_disconnect(X.c);
  return 0;
}
