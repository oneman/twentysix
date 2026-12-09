/* telephone.c - the game of telephone, played with good equipment.
 *
 * A string goes from keyboard scancodes to ascii, to words made only of
 * the 26 lowercase letters, to morse code (heard through PipeWire), to
 * the NATO alphabet, to instructions for drawing each letter, to 5x5
 * pixels, and is then read back to text. Every stage is made only from
 * the one before it, so the final text proves nothing was lost.
 *
 *   telephone [-t] [-s] [-w wpm] [-f hz] [-o out.wav] [text ...]
 *
 *   -t  text only, no window       -s  silent, no PipeWire
 *   -w  morse speed (default 18)   -f  tone frequency (default 600)
 *   -o  also write the morse to a WAV file
 *   -c  check the tables: every stroke list draws its letter exactly,
 *       and every printable ascii character survives the pipeline
 *
 * With no text the window starts empty: type into it. Return replays
 * the morse, Escape quits. Without a window, lines are read from stdin.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "audio.h"
#include "letters.h"
#include "pipeline.h"
#include "table.h"
#include "window.h"

static void print_letters(const char *label, const int *l, size_t n)
{
  size_t i;

  printf("%-9s", label);
  for (i = 0; i < n; i++)
    putchar(l[i] == PL_BREAK ? ' ' : l[i] < NLETTERS ? 'a' + l[i] : '?');
  putchar('\n');
}

static void print_pixels(const struct pipeline *p)
{
  size_t start, i;
  int r, c;
  const size_t per = 12;

  for (start = 0; start < p->nletters3; start += per) {
    for (r = 0; r < GRID; r++) {
      printf("%-9s", start == 0 && r == 0 ? "pixels" : "");
      for (i = start; i < p->nletters3 && i < start + per; i++) {
        for (c = 0; c < GRID; c++)
          putchar(p->letters3[i] != PL_BREAK &&
                  (p->pixels[i] >> (r * GRID + c) & 1) ? '#' : '.');
        putchar(' ');
      }
      putchar('\n');
    }
    putchar('\n');
  }
}

static void print_stages(const struct pipeline *p)
{
  size_t i;

  printf("%-9s%s\n", "text", p->input);
  printf("%-9s", "keys");
  for (i = 0; i < p->nkeys; i++) printf("%02x ", p->keys[i]);
  printf("\n%-9s", "ascii");
  for (i = 0; i < p->nascii; i++) printf("%02x ", p->ascii[i]);
  printf("\n%-9s%s\n", "words", p->words);
  printf("%-9s%s\n", "morse", p->morse);
  print_letters("letters", p->letters1, p->nletters1);
  printf("%-9s%s\n", "nato", p->nato);
  print_letters("letters", p->letters2, p->nletters2);
  printf("%-9s%s\n", "drawing", p->drawing);
  print_pixels(p);
  printf("%-9s%s\n", "words", p->words2);
  printf("%-9s%s\n", "text", p->output);
  printf("%-9s%s", "result", p->ok ? "same as the input" : "DIFFERENT from the input");
  if (p->skipped) printf(" (%zu characters with no table entry left out)", p->skipped);
  printf("\n");
}

static int self_check(struct pipeline *p)
{
  char all[0x7f - 0x20 + 1];
  int l, c, bad = 0;

  for (l = 0; l < NLETTERS; l++)
    if (strokes_raster(LETTER_TABLE[l].strokes) != glyph_bits(l)) {
      printf("strokes for %c do not draw the 5x5 letter\n", 'a' + l);
      bad = 1;
    }
  for (c = 0x20; c < 0x7f; c++) {
    all[c - 0x20] = c;
    if (ascii_from_scancode(ASCII_TABLE[c - 0x20].set1, ASCII_TABLE[c - 0x20].shift) != c) {
      printf("scancode for 0x%02x is not unique\n", c);
      bad = 1;
    }
  }
  all[0x7f - 0x20] = 0;
  pipeline_run(p, all);
  if (!p->ok) {
    printf("round trip failed:\n  in  %s\n  out %s\n", all, p->output);
    bad = 1;
  }
  pipeline_free(p);
  printf("%s\n", bad ? "check failed" : "check passed: 26 drawings, 95 characters");
  return bad;
}

int main(int argc, char **argv)
{
  int textonly = 0, silent = 0, wpm = 18, o, audio = 0, ret = 0;
  double freq = 600;
  const char *wav = NULL;
  char text[PL_MAX + 1] = "";
  struct pipeline *p = calloc(1, sizeof *p);

  while ((o = getopt(argc, argv, "tsw:f:o:ch")) != -1)
    switch (o) {
    case 't': textonly = 1; break;
    case 's': silent = 1; break;
    case 'w': wpm = atoi(optarg); break;
    case 'f': freq = atof(optarg); break;
    case 'o': wav = optarg; break;
    case 'c': return p ? self_check(p) : 1;
    default:
      fprintf(stderr, "usage: %s [-t] [-s] [-w wpm] [-f hz] [-o out.wav] [-c] [text ...]\n", argv[0]);
      return o == 'h' ? 0 : 2;
    }
  for (o = optind; o < argc; o++) {
    if (o > optind) strncat(text, " ", PL_MAX - strlen(text));
    strncat(text, argv[o], PL_MAX - strlen(text));
  }
  if (!p) return 1;

  if (!silent) {
    if (audio_open() == 0) audio = 1;
    else fprintf(stderr, "telephone: no PipeWire, morse will not be heard\n");
  }

  if (!textonly && getenv("DISPLAY")) {
    ret = window_run(text, wpm, freq, audio);
    if (ret >= 0) goto done;
    fprintf(stderr, "telephone: no X display, using text only\n");
    ret = 0;
  }

  for (;;) {
    char line[PL_MAX + 2];
    float *s;
    size_t n;

    if (!*text) {
      if (optind < argc || !fgets(line, sizeof line, stdin)) break;
      line[strcspn(line, "\n")] = 0;
      strcpy(text, line);
    }
    pipeline_run(p, text);
    print_stages(p);
    if (!p->ok) ret = 1;
    if (audio || wav) {
      s = morse_render(p->morse, wpm, freq, &n);
      if (wav && wav_write(wav, s, n)) perror(wav);
      if (audio) {
        /* wait for it to play, but give up if nothing is pulling samples */
        size_t waited = 0, limit = n / (AUDIO_RATE / 50) + 150;
        audio_play(s, n);
        while (audio_busy() && waited++ < limit) usleep(20000);
        if (audio_busy()) fprintf(stderr, "telephone: PipeWire did not play the morse\n");
      }
      free(s);
    }
    pipeline_free(p);
    if (optind < argc) break;
    *text = 0;
    putchar('\n');
  }

done:
  if (audio) audio_close();
  free(p);
  return ret;
}
