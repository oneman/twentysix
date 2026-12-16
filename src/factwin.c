/* factwin.c - a plain xcb window for the fact programs. */
#include <stdlib.h>
#include <string.h>

#include <xcb/xcb.h>

#include "factwin.h"
#include "font.h"

static struct {
  xcb_connection_t *c;
  xcb_screen_t *scr;
  xcb_window_t win;
  xcb_pixmap_t pix;
  xcb_gcontext_t gc;
  xcb_atom_t wm_delete;
  int w, h, pw, ph;
} X;

static xcb_atom_t atom(const char *name)
{
  xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(
      X.c, xcb_intern_atom(X.c, 0, strlen(name), name), NULL);
  xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
  free(r);
  return a;
}

static void color(unsigned rgb)
{
  uint32_t v = rgb;
  xcb_change_gc(X.c, X.gc, XCB_GC_FOREGROUND, &v);
}

void fw_fill(int x, int y, int w, int h, unsigned rgb)
{
  xcb_rectangle_t r = { x, y, w, h };
  if (w <= 0 || h <= 0) return;
  color(rgb);
  xcb_poly_fill_rectangle(X.c, X.pix, X.gc, 1, &r);
}

void fw_frame(int x, int y, int w, int h, int t, unsigned rgb)
{
  fw_fill(x, y, w, t, rgb);
  fw_fill(x, y + h - t, w, t, rgb);
  fw_fill(x, y + t, t, h - 2 * t, rgb);
  fw_fill(x + w - t, y + t, t, h - 2 * t, rgb);
}

int fw_textw(const char *s)
{
  return FW_SCALE * font_width(s, strlen(s));
}

int fw_text(int x, int y, const char *s, unsigned rgb)
{
  xcb_rectangle_t r[256];
  const char *rows[GRID];
  int n = 0, x0 = x, first, w, row, c, e;

  y += 2;
  color(rgb);
  for (; *s; s++) {
    w = font_glyph((unsigned char)*s, rows, &first);
    for (row = 0; row < GRID; row++)
      for (c = 0; c < w; c = e) {      /* one rectangle per run of pixels */
        if (rows[row][first + c] != '#') { e = c + 1; continue; }
        for (e = c; e < w && rows[row][first + e] == '#'; e++) ;
        if (n == 256) { xcb_poly_fill_rectangle(X.c, X.pix, X.gc, n, r); n = 0; }
        r[n].x = x + c * FW_SCALE; r[n].y = y + row * FW_SCALE;
        r[n].width = (e - c) * FW_SCALE; r[n].height = FW_SCALE;
        n++;
      }
    x += (w ? w + 1 : FONT_SPACE) * FW_SCALE;
  }
  if (n) xcb_poly_fill_rectangle(X.c, X.pix, X.gc, n, r);
  return x - x0;
}

int fw_wrap(int x, int y, int w, const char *s, unsigned rgb)
{
  char line[512];
  int y0 = y;

  while (*s) {
    size_t n = 0, fit = 0;
    while (s[n] && n < sizeof line - 1) {   /* the most whole words that fit */
      while (s[n] == ' ') n++;
      while (s[n] && s[n] != ' ') n++;
      if (FW_SCALE * font_width(s, n) > w && fit) break;
      fit = n;
    }
    if (fit > sizeof line - 1) fit = sizeof line - 1;
    memcpy(line, s, fit);
    line[fit] = 0;
    fw_text(x, y, line, rgb);
    y += FW_LINE;
    s += fit;
    while (*s == ' ') s++;
  }
  return y - y0;
}

static void width(int t)
{
  uint32_t v[2] = { t > 1 ? t : 0, XCB_CAP_STYLE_ROUND };
  xcb_change_gc(X.c, X.gc, XCB_GC_LINE_WIDTH | XCB_GC_CAP_STYLE, v);
}

void fw_line(int x0, int y0, int x1, int y1, int t, unsigned rgb)
{
  xcb_point_t p[2] = { { x0, y0 }, { x1, y1 } };
  color(rgb);
  width(t);
  xcb_poly_line(X.c, XCB_COORD_MODE_ORIGIN, X.pix, X.gc, 2, p);
}

void fw_arc(int cx, int cy, int r, int a0, int a1, int t, unsigned rgb)
{
  xcb_arc_t a = { cx - r, cy - r, 2 * r, 2 * r, a0 * 64, (a1 - a0) * 64 };
  if (r <= 0) return;
  color(rgb);
  width(t);
  xcb_poly_arc(X.c, X.pix, X.gc, 1, &a);
}

void fw_circle(int cx, int cy, int r, int t, unsigned rgb)
{
  fw_arc(cx, cy, r, 0, 360, t, rgb);
}

void fw_disc(int cx, int cy, int r, unsigned rgb)
{
  xcb_arc_t a = { cx - r, cy - r, 2 * r, 2 * r, 0, 360 * 64 };
  if (r <= 0) return;
  color(rgb);
  xcb_poly_fill_arc(X.c, X.pix, X.gc, 1, &a);
}

void fw_poly(const int *xy, int n, unsigned rgb)
{
  xcb_point_t p[64];
  int i;
  if (n < 3) return;
  if (n > 64) n = 64;
  for (i = 0; i < n; i++) { p[i].x = xy[2 * i]; p[i].y = xy[2 * i + 1]; }
  color(rgb);
  xcb_fill_poly(X.c, X.pix, X.gc, XCB_POLY_SHAPE_COMPLEX, XCB_COORD_MODE_ORIGIN, n, p);
}

void fw_title(const char *title)
{
  xcb_change_property(X.c, XCB_PROP_MODE_REPLACE, X.win, XCB_ATOM_WM_NAME,
                      XCB_ATOM_STRING, 8, strlen(title), title);
}

static void resize_pixmap(void)
{
  if (X.pix && X.pw >= X.w && X.ph >= X.h) return;
  if (X.pix) xcb_free_pixmap(X.c, X.pix);
  X.pw = X.w; X.ph = X.h;
  X.pix = xcb_generate_id(X.c);
  xcb_create_pixmap(X.c, X.scr->root_depth, X.pix, X.win, X.pw, X.ph);
}

int fw_open(const char *title, int w, int h)
{
  uint32_t v[2];

  X.c = xcb_connect(NULL, NULL);
  if (xcb_connection_has_error(X.c)) { xcb_disconnect(X.c); return -1; }
  X.scr = xcb_setup_roots_iterator(xcb_get_setup(X.c)).data;
  X.w = w; X.h = h;

  X.win = xcb_generate_id(X.c);
  v[0] = 0;
  v[1] = XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_KEY_PRESS |
         XCB_EVENT_MASK_STRUCTURE_NOTIFY;
  xcb_create_window(X.c, XCB_COPY_FROM_PARENT, X.win, X.scr->root, 0, 0,
                    w, h, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                    X.scr->root_visual, XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK, v);
  fw_title(title);
  X.wm_delete = atom("WM_DELETE_WINDOW");
  xcb_change_property(X.c, XCB_PROP_MODE_REPLACE, X.win, atom("WM_PROTOCOLS"),
                      XCB_ATOM_ATOM, 32, 1, &X.wm_delete);

  X.gc = xcb_generate_id(X.c);
  {
    uint32_t gv[2] = { 0xffffff, 0 };
    xcb_create_gc(X.c, X.gc, X.win, XCB_GC_FOREGROUND | XCB_GC_BACKGROUND, gv);
  }
  resize_pixmap();
  xcb_map_window(X.c, X.win);
  xcb_flush(X.c);
  return 0;
}

void fw_run(void (*draw)(int w, int h), int (*key)(int keycode))
{
  xcb_generic_event_t *ev;
  int quit = 0;

  while (!quit && (ev = xcb_wait_for_event(X.c))) {
    int dirty = 0;
    do {
      switch (ev->response_type & 0x7f) {
      case XCB_EXPOSE: dirty = 1; break;
      case XCB_CONFIGURE_NOTIFY: {
        xcb_configure_notify_event_t *ce = (void *)ev;
        if (ce->width != X.w || ce->height != X.h) {
          X.w = ce->width; X.h = ce->height;
          resize_pixmap();
          dirty = 1;
        }
        break;
      }
      case XCB_CLIENT_MESSAGE:
        if (((xcb_client_message_event_t *)ev)->data.data32[0] == X.wm_delete) quit = 1;
        break;
      case XCB_KEY_PRESS: {
        int r = key(((xcb_key_press_event_t *)ev)->detail);
        if (r < 0) quit = 1;
        else if (r > 0) dirty = 1;
        break;
      }
      }
      free(ev);
    } while (!quit && (ev = xcb_poll_for_event(X.c)));
    if (dirty && !quit) {
      draw(X.w, X.h);
      xcb_copy_area(X.c, X.pix, X.win, X.gc, 0, 0, 0, 0, X.w, X.h);
      xcb_flush(X.c);
    }
  }
  xcb_disconnect(X.c);
}
