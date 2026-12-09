/* pipeline.c - the encoders and decoders behind each stage. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "letters.h"
#include "pipeline.h"
#include "table.h"

static const char *const DIGIT[10] = {
  "zero", "one", "two", "three", "four",
  "five", "six", "seven", "eight", "nine"
};

#define SHIFT_MAKE 0x2a
#define BREAK 0x80

/* ------------------------------------------------------------------ */
/* growing strings                                                     */

struct sb { char *s; size_t n, cap; };

static void sb_add(struct sb *b, const char *s)
{
  size_t l = strlen(s);

  if (b->n + l + 1 > b->cap) {
    b->cap = (b->n + l + 1) * 2;
    b->s = realloc(b->s, b->cap);
    if (!b->s) { perror("realloc"); exit(1); }
  }
  memcpy(b->s + b->n, s, l + 1);
  b->n += l;
}

static char *sb_done(struct sb *b)
{
  if (!b->s) sb_add(b, "");
  return b->s;
}

static void *xmalloc(size_t n)
{
  void *p = calloc(n ? n : 1, 1);
  if (!p) { perror("calloc"); exit(1); }
  return p;
}

/* ------------------------------------------------------------------ */
/* tables                                                              */

static const struct ascii_row *ascii_row(int c)
{
  if (c < 0x20 || c > 0x7e) return NULL;
  return &ASCII_TABLE[c - 0x20];
}

int ascii_from_scancode(unsigned char set1, int shift)
{
  int i;

  for (i = 0; i < NASCII; i++)
    if (ASCII_TABLE[i].set1 == set1 && ASCII_TABLE[i].shift == !!shift)
      return ASCII_TABLE[i].code;
  return -1;
}

unsigned glyph_bits(int l)
{
  unsigned b = 0;
  int r, c;

  for (r = 0; r < GRID; r++)
    for (c = 0; c < GRID; c++)
      if (LETTERS[l][r][c] == '#') b |= 1u << (r * GRID + c);
  return b;
}

/* ------------------------------------------------------------------ */
/* drawing: strokes on the 5x5 grid                                     */

static void line(unsigned *b, int x0, int y0, int x1, int y1)
{
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, e2;

  for (;;) {
    if (x0 >= 0 && x0 < GRID && y0 >= 0 && y0 < GRID)
      *b |= 1u << (y0 * GRID + x0);
    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

unsigned strokes_raster(const char *s)
{
  unsigned b = 0;
  int px = -1, py = -1;

  for (; *s; s++) {
    if (*s == ' ') { px = -1; continue; }
    if (*s == '-') continue;
    if (s[0] >= '0' && s[0] <= '9' && s[1] >= '0' && s[1] <= '9') {
      int x = s[0] - '0', y = s[1] - '0';
      line(&b, px < 0 ? x : px, px < 0 ? y : py, x, y);
      px = x; py = y; s++;
    }
  }
  return b;
}

/* "10-30-34 12-22" -> "down one zero line three zero line three four up
 * down one two line two two up" */
static void strokes_to_words(struct sb *out, const char *s)
{
  int pen = 0;

  for (; *s; s++) {
    if (*s == ' ' || *s == '-') continue;
    if (s[1] < '0' || s[1] > '9') break;
    if (!pen) { if (out->n && out->s[out->n - 1] != ' ') sb_add(out, " ");
                sb_add(out, "down "); pen = 1; }
    else sb_add(out, " line ");
    sb_add(out, DIGIT[s[0] - '0']);
    sb_add(out, " ");
    sb_add(out, DIGIT[s[1] - '0']);
    s++;
    if (s[1] == ' ' || s[1] == 0) { sb_add(out, " up"); pen = 0; }
  }
}

static int digit_word(const char *w, size_t n)
{
  int i;

  for (i = 0; i < 10; i++)
    if (strlen(DIGIT[i]) == n && !strncmp(DIGIT[i], w, n)) return i;
  return -1;
}

/* the inverse of strokes_to_words, for one letter's worth of words */
static void words_to_strokes(struct sb *out, const char *s, const char *end)
{
  char pt[4];
  int want = 0, xy[2], k = 0, d;

  while (s < end) {
    const char *w;
    size_t n;

    while (s < end && *s == ' ') s++;
    w = s;
    while (s < end && *s != ' ') s++;
    n = s - w;
    if (!n) break;
    if (n == 4 && !strncmp(w, "down", 4)) { if (out->n) sb_add(out, " "); want = 1; k = 0; }
    else if (n == 4 && !strncmp(w, "line", 4)) { sb_add(out, "-"); k = 0; }
    else if (n == 2 && !strncmp(w, "up", 2)) want = 0;
    else if (want && (d = digit_word(w, n)) >= 0) {
      xy[k++] = d;
      if (k == 2) { sprintf(pt, "%d%d", xy[0], xy[1]); sb_add(out, pt); k = 0; }
    }
  }
}

/* ------------------------------------------------------------------ */
/* letter streams                                                       */

/* split "a b / c" style text into tokens; calls f for each letter field
 * with the text between separators, or with NULL for a word break */
static size_t parse_stream(const char *s, const char *sep, int *out,
                           int (*f)(const char *, size_t))
{
  size_t n = 0, sl = strlen(sep);

  while (*s) {
    const char *e;

    if (*s == ' ') { s++; continue; }
    if (*s == '/') { out[n++] = PL_BREAK; s++; continue; }
    e = strstr(s, sep);
    if (!e) e = s + strlen(s);
    {
      const char *t = e;
      while (t > s && t[-1] == ' ') t--;
      out[n++] = f(s, t - s);
    }
    s = *e ? e + sl : e;
  }
  return n;
}

static int morse_letter(const char *s, size_t n)
{
  int l;

  for (l = 0; l < NLETTERS; l++)
    if (strlen(LETTER_TABLE[l].morse) == n && !strncmp(LETTER_TABLE[l].morse, s, n))
      return l;
  return '?';
}

static int nato_letter(const char *s, size_t n)
{
  int l;

  for (l = 0; l < NLETTERS; l++)
    if (strlen(LETTER_TABLE[l].nato) == n && !strncmp(LETTER_TABLE[l].nato, s, n))
      return l;
  return '?';
}

static int recognise(unsigned b)
{
  int l, best = 0, bd = 26;

  for (l = 0; l < NLETTERS; l++) {
    int d = __builtin_popcount(glyph_bits(l) ^ b);
    if (d < bd) { bd = d; best = l; }
  }
  return best;
}

/* words text -> letter stream (letters of each word, break between) */
static void letters_to_words(struct sb *out, const int *l, size_t n)
{
  size_t i;
  char c[2] = { 0, 0 };

  for (i = 0; i < n; i++) {
    if (l[i] == PL_BREAK) { sb_add(out, " "); continue; }
    c[0] = l[i] >= 0 && l[i] < NLETTERS ? 'a' + l[i] : '?';
    sb_add(out, c);
  }
}

/* ------------------------------------------------------------------ */
/* the stages                                                           */

static void text_to_keys(struct pipeline *p)
{
  size_t i;

  p->nkeys = 0;
  for (i = 0; i < p->ninput; i++) {
    const struct ascii_row *r = ascii_row((unsigned char)p->input[i]);
    if (!r) { p->skipped++; continue; }
    if (r->shift) p->keys[p->nkeys++] = SHIFT_MAKE;
    p->keys[p->nkeys++] = r->set1;
    p->keys[p->nkeys++] = r->set1 | BREAK;
    if (r->shift) p->keys[p->nkeys++] = SHIFT_MAKE | BREAK;
  }
}

static void keys_to_ascii(struct pipeline *p)
{
  size_t i;
  int shift = 0, c;

  p->nascii = 0;
  for (i = 0; i < p->nkeys; i++) {
    unsigned char k = p->keys[i];
    if ((k & ~BREAK) == SHIFT_MAKE) { shift = !(k & BREAK); continue; }
    if (k & BREAK) continue;
    if ((c = ascii_from_scancode(k, shift)) >= 0) p->ascii[p->nascii++] = c;
  }
}

static char *ascii_to_words(const unsigned char *a, size_t n)
{
  struct sb b = { 0 };
  size_t i;

  for (i = 0; i < n; i++) {
    const struct ascii_row *r = ascii_row(a[i]);
    if (!r) continue;
    if (b.n) sb_add(&b, " ");
    sb_add(&b, r->words);
  }
  return sb_done(&b);
}

/* each word becomes morse letters separated by spaces, words by " / " */
static char *words_to_morse(const char *w)
{
  struct sb b = { 0 };
  int first = 1;

  for (; *w; w++) {
    if (*w == ' ') { sb_add(&b, " / "); first = 1; continue; }
    if (*w < 'a' || *w > 'z') continue;
    if (!first) sb_add(&b, " ");
    sb_add(&b, LETTER_TABLE[*w - 'a'].morse);
    first = 0;
  }
  return sb_done(&b);
}

static char *letters_to_nato(const int *l, size_t n)
{
  struct sb b = { 0 };
  size_t i;

  for (i = 0; i < n; i++) {
    if (l[i] == PL_BREAK) { sb_add(&b, " /"); continue; }
    if (b.n) sb_add(&b, " ");
    sb_add(&b, l[i] < NLETTERS ? LETTER_TABLE[l[i]].nato : "unknown");
  }
  return sb_done(&b);
}

static char *letters_to_drawing(const int *l, size_t n)
{
  struct sb b = { 0 };
  size_t i;

  for (i = 0; i < n; i++) {
    if (l[i] == PL_BREAK) { sb_add(&b, " /"); continue; }
    if (b.n) sb_add(&b, b.s[b.n - 1] == '/' ? " " : " ; ");
    if (l[i] < NLETTERS) strokes_to_words(&b, LETTER_TABLE[l[i]].strokes);
  }
  return sb_done(&b);
}

/* drawing -> pixels; the letter stream keeps PL_BREAK where '/' was */
static size_t drawing_to_pixels(const char *d, unsigned *px, int *brk)
{
  size_t n = 0;

  while (*d) {
    const char *e = d;
    while (*e && *e != ';' && *e != '/') e++;
    {
      struct sb s = { 0 };
      const char *t = d;
      while (t < e && *t == ' ') t++;
      if (t < e) {
        words_to_strokes(&s, d, e);
        px[n] = strokes_raster(sb_done(&s));
        brk[n++] = 0;
        free(s.s);
      }
    }
    if (*e == '/') { px[n] = 0; brk[n++] = 1; }
    d = *e ? e + 1 : e;
  }
  return n;
}

static void words_to_text(const char *w, char *out)
{
  size_t n = 0;
  int cap = 0, i;

  while (*w && n < PL_MAX) {
    const char *e;
    size_t l;

    while (*w == ' ') w++;
    e = w;
    while (*e && *e != ' ') e++;
    l = e - w;
    if (!l) break;
    if (l == 7 && !strncmp(w, "capital", 7)) cap = 1;
    else if (l == 1 && *w >= 'a' && *w <= 'z') {
      out[n++] = cap ? *w - 'a' + 'A' : *w;
      cap = 0;
    } else {
      for (i = 0; i < NASCII; i++)
        if (strlen(ASCII_TABLE[i].words) == l && !strncmp(ASCII_TABLE[i].words, w, l)) {
          out[n++] = ASCII_TABLE[i].code;
          break;
        }
      if (i == NASCII) out[n++] = '?';
    }
    w = e;
  }
  out[n] = 0;
}

void pipeline_run(struct pipeline *p, const char *text)
{
  size_t i, n;
  int *brk;
  struct sb w2 = { 0 };

  memset(p, 0, sizeof *p);
  strncpy(p->input, text, PL_MAX);
  p->ninput = strlen(p->input);

  text_to_keys(p);
  keys_to_ascii(p);
  p->words = ascii_to_words(p->ascii, p->nascii);
  p->morse = words_to_morse(p->words);

  n = strlen(p->morse) + 1;
  p->letters1 = xmalloc(n * sizeof(int));
  p->nletters1 = parse_stream(p->morse, " ", p->letters1, morse_letter);

  p->nato = letters_to_nato(p->letters1, p->nletters1);
  n = strlen(p->nato) + 1;
  p->letters2 = xmalloc(n * sizeof(int));
  p->nletters2 = parse_stream(p->nato, " ", p->letters2, nato_letter);

  p->drawing = letters_to_drawing(p->letters2, p->nletters2);
  n = p->nletters2 + 1;
  p->pixels = xmalloc(n * sizeof(unsigned));
  p->letters3 = xmalloc(n * sizeof(int));
  brk = xmalloc(n * sizeof(int));
  p->nletters3 = drawing_to_pixels(p->drawing, p->pixels, brk);
  for (i = 0; i < p->nletters3; i++)
    p->letters3[i] = brk[i] ? PL_BREAK : recognise(p->pixels[i]);
  free(brk);

  letters_to_words(&w2, p->letters3, p->nletters3);
  p->words2 = sb_done(&w2);
  words_to_text(p->words2, p->output);

  /* compare against the characters that have a table entry */
  {
    char want[PL_MAX + 1];
    size_t k = 0;
    for (i = 0; i < p->ninput; i++)
      if (ascii_row((unsigned char)p->input[i])) want[k++] = p->input[i];
    want[k] = 0;
    p->ok = !strcmp(want, p->output);
  }
}

void pipeline_free(struct pipeline *p)
{
  free(p->words); free(p->morse); free(p->letters1); free(p->nato);
  free(p->letters2); free(p->drawing); free(p->pixels); free(p->letters3);
  free(p->words2);
}
