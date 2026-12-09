/* window.h - the pipeline drawn in an X window through xcb. */
#ifndef WINDOW_H
#define WINDOW_H

/* Show text (may be empty) and let the user type. Returns the exit
 * status, or -1 if no X display could be opened. */
int window_run(const char *text, int wpm, double freq, int audio);

#endif
