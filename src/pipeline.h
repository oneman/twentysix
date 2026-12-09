/* pipeline.h - pass a string through every encoding in the tables and back.
 *
 * Each stage is produced only from the output of the stage before it, so
 * a mistake anywhere shows up as a difference at the end:
 *
 *   text -> keys (PS/2 set 1 bytes) -> ascii -> words (letters only)
 *        -> morse -> letters -> nato -> letters -> drawing instructions
 *        -> pixels (5x5 rasterised) -> letters -> words -> text
 */
#ifndef PIPELINE_H
#define PIPELINE_H

#include <stddef.h>

#define PL_MAX 4096           /* input characters */
#define PL_BREAK (-1)         /* word boundary in a letter stream */

struct pipeline {
  char input[PL_MAX + 1];
  size_t ninput;

  unsigned char keys[PL_MAX * 4]; /* scancode bytes, make and break */
  size_t nkeys;

  unsigned char ascii[PL_MAX];    /* bytes decoded from the keys */
  size_t nascii;

  char *words;     /* "capital h i space ..." */
  char *morse;     /* "...._ .. / ..." */
  int *letters1;   /* decoded from morse, PL_BREAK between words */
  size_t nletters1;
  char *nato;      /* "hotel india / ..." */
  int *letters2;   /* decoded from nato */
  size_t nletters2;
  char *drawing;   /* "down one zero line one four up ; ..." */
  unsigned *pixels;/* 25-bit 5x5 bitmaps rasterised from the drawing */
  int *letters3;   /* recognised from the pixels */
  size_t nletters3;
  char *words2;    /* words rebuilt from letters3 */
  char output[PL_MAX + 1]; /* text decoded from words2 */

  int ok;          /* output == input */
  size_t skipped;  /* input characters with no table entry */
};

void pipeline_run(struct pipeline *p, const char *text);
void pipeline_free(struct pipeline *p);

/* helpers shared with the window */
unsigned glyph_bits(int letter);            /* bitmap from letters.h */
unsigned strokes_raster(const char *strokes); /* bitmap from "xy-xy ..." */
int ascii_from_scancode(unsigned char set1, int shift); /* -1 if none */

#endif
