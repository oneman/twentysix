/* audio.h - morse code as sound: rendered to samples, played through
 * PipeWire or written to a WAV file. */
#ifndef AUDIO_H
#define AUDIO_H

#include <stddef.h>

#define AUDIO_RATE 48000

/* Render a morse stage string ("._ _... / ...") to mono float samples.
 * Timing is PARIS standard: dit 1 unit, dah 3, gap inside a letter 1,
 * between letters 3, between words 7. Returns a malloc'd buffer. */
float *morse_render(const char *morse, int wpm, double freq, size_t *n);

/* Sample offset at which each morse symbol starts, for following along;
 * returns how many morse letters start before sample pos. */
size_t morse_letter_at(const char *morse, int wpm, size_t pos);

int  audio_open(void);                     /* 0 on success */
void audio_play(const float *s, size_t n); /* replaces what is playing */
size_t audio_position(void);               /* samples played so far */
int  audio_busy(void);
void audio_close(void);

int wav_write(const char *path, const float *s, size_t n);

#endif
