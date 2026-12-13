/* factwin.h - a plain xcb window for the fact programs (src/factNNx.c).
 *
 * Open a window, then fw_run() calls draw whenever the window needs
 * painting (drawing goes to an off-screen pixmap that is copied in when
 * draw returns) and key for every key press, with its X keycode.
 */
#ifndef FACTWIN_H
#define FACTWIN_H

#define FW_CHAR_W 6     /* the "fixed" core font */
#define FW_CHAR_H 13

/* X keycodes (evdev) */
enum { FW_ESCAPE = 9, FW_MINUS = 20, FW_EQUAL = 21, FW_Q = 24, FW_SPACE = 65,
       FW_KP_MINUS = 82, FW_KP_PLUS = 86, FW_UP = 111, FW_LEFT = 113,
       FW_RIGHT = 114, FW_DOWN = 116 };

/* Returns 0, or -1 if no X display could be opened. */
int fw_open(const char *title, int w, int h);

/* draw(w, h) paints the whole window. key(keycode) returns 0 to do
 * nothing, 1 to redraw or -1 to quit. Returns when the window closes. */
void fw_run(void (*draw)(int w, int h), int (*key)(int keycode));

void fw_title(const char *title);
void fw_fill(int x, int y, int w, int h, unsigned rgb);
void fw_frame(int x, int y, int w, int h, int t, unsigned rgb);
void fw_text(int x, int y, const char *s, unsigned rgb);   /* y is the top */

#endif
