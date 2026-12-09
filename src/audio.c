/* audio.c - morse tones through a PipeWire playback stream. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

#include "audio.h"

/* ------------------------------------------------------------------ */
/* rendering                                                            */

static size_t unit_samples(int wpm)
{
  if (wpm < 1) wpm = 1;
  return (size_t)(AUDIO_RATE * 1.2 / wpm); /* PARIS: dit = 1.2 s / wpm */
}

/* walk the morse string calling f(on, units) for each tone or gap */
static void walk(const char *m, void (*f)(void *, int, int), void *ctx)
{
  int prev = 0; /* 0 start, 1 symbol, 2 letter gap, 3 word gap */

  for (; *m; m++) {
    if (*m == '.' || *m == '_') {
      if (prev == 1) f(ctx, 0, 1);
      else if (prev == 2) f(ctx, 0, 3);
      else if (prev == 3) f(ctx, 0, 7);
      f(ctx, 1, *m == '.' ? 1 : 3);
      prev = 1;
    } else if (*m == '/') prev = 3;
    else if (*m == ' ' && prev == 1) prev = 2;
  }
  f(ctx, 0, 7);
}

struct render { float *s; size_t n, unit; double freq, phase; };

static void count_units(void *ctx, int on, int units)
{
  (void)on;
  ((struct render *)ctx)->n += units * ((struct render *)ctx)->unit;
}

static void emit(void *ctx, int on, int units)
{
  struct render *r = ctx;
  size_t len = units * r->unit, ramp = AUDIO_RATE / 200, i; /* 5 ms */

  for (i = 0; i < len; i++) {
    float v = 0;
    if (on) {
      double env = 1;
      if (i < ramp) env = 0.5 - 0.5 * cos(M_PI * i / ramp);
      else if (len - i < ramp) env = 0.5 - 0.5 * cos(M_PI * (len - i) / ramp);
      v = 0.4 * env * sin(r->phase);
      r->phase += 2 * M_PI * r->freq / AUDIO_RATE;
    }
    r->s[r->n++] = v;
  }
}

float *morse_render(const char *morse, int wpm, double freq, size_t *n)
{
  struct render r = { 0 };

  r.unit = unit_samples(wpm);
  r.freq = freq;
  walk(morse, count_units, &r);
  r.s = calloc(r.n ? r.n : 1, sizeof(float));
  if (!r.s) { perror("calloc"); exit(1); }
  *n = r.n;
  r.n = 0;
  walk(morse, emit, &r);
  return r.s;
}

size_t morse_letter_at(const char *morse, int wpm, size_t pos)
{
  /* count letters whose first tone starts at or before pos */
  size_t unit = unit_samples(wpm), at = 0, letters = 0;
  int prev = 0;
  const char *m;

  for (m = morse; *m; m++) {
    if (*m == '.' || *m == '_') {
      if (prev == 1) at += unit;
      else if (prev == 2) at += 3 * unit;
      else if (prev == 3) at += 7 * unit;
      if (prev != 1) {
        if (at > pos) break;
        letters++;
      }
      at += (*m == '.' ? 1 : 3) * unit;
      prev = 1;
    } else if (*m == '/') prev = 3;
    else if (*m == ' ' && prev == 1) prev = 2;
  }
  return letters;
}

/* ------------------------------------------------------------------ */
/* PipeWire                                                             */

static struct {
  struct pw_thread_loop *loop;
  struct pw_stream *stream;
  float *buf;
  size_t n, pos;
} A;

static void on_process(void *data)
{
  struct pw_buffer *b;
  struct spa_buffer *sb;
  float *dst;
  uint32_t i, frames;

  (void)data;
  if (!(b = pw_stream_dequeue_buffer(A.stream))) return;
  sb = b->buffer;
  if (!(dst = sb->datas[0].data)) return;
  frames = sb->datas[0].maxsize / sizeof(float);
  if (b->requested && b->requested < frames) frames = b->requested;
  for (i = 0; i < frames; i++)
    dst[i] = A.pos < A.n ? A.buf[A.pos++] : 0.0f;
  sb->datas[0].chunk->offset = 0;
  sb->datas[0].chunk->stride = sizeof(float);
  sb->datas[0].chunk->size = frames * sizeof(float);
  pw_stream_queue_buffer(A.stream, b);
}

static const struct pw_stream_events stream_events = {
  PW_VERSION_STREAM_EVENTS,
  .process = on_process,
};

int audio_open(void)
{
  uint8_t pod[1024];
  struct spa_pod_builder bld = SPA_POD_BUILDER_INIT(pod, sizeof pod);
  const struct spa_pod *params[1];
  struct spa_audio_info_raw info = {
    .format = SPA_AUDIO_FORMAT_F32, .rate = AUDIO_RATE, .channels = 1,
    .position = { SPA_AUDIO_CHANNEL_MONO },
  };

  pw_init(NULL, NULL);
  A.loop = pw_thread_loop_new("twentysix-audio", NULL);
  if (!A.loop) return -1;
  A.stream = pw_stream_new_simple(
      pw_thread_loop_get_loop(A.loop), "twentysix morse",
      pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio",
                        PW_KEY_MEDIA_CATEGORY, "Playback",
                        PW_KEY_MEDIA_ROLE, "Notification", NULL),
      &stream_events, NULL);
  if (!A.stream) { pw_thread_loop_destroy(A.loop); A.loop = NULL; return -1; }
  params[0] = spa_format_audio_raw_build(&bld, SPA_PARAM_EnumFormat, &info);
  if (pw_stream_connect(A.stream, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                        PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS |
                        PW_STREAM_FLAG_RT_PROCESS, params, 1) < 0) {
    pw_stream_destroy(A.stream);
    pw_thread_loop_destroy(A.loop);
    A.loop = NULL;
    return -1;
  }
  pw_thread_loop_start(A.loop);
  return 0;
}

void audio_play(const float *s, size_t n)
{
  float *copy = malloc((n ? n : 1) * sizeof(float)), *old;

  if (!copy) return;
  memcpy(copy, s, n * sizeof(float));
  if (!A.loop) { free(copy); return; }
  pw_thread_loop_lock(A.loop);
  old = A.buf;
  A.buf = copy; A.n = n; A.pos = 0;
  pw_thread_loop_unlock(A.loop);
  free(old);
}

size_t audio_position(void)
{
  size_t p;
  if (!A.loop) return 0;
  pw_thread_loop_lock(A.loop);
  p = A.pos;
  pw_thread_loop_unlock(A.loop);
  return p;
}

int audio_busy(void)
{
  int b;
  if (!A.loop) return 0;
  pw_thread_loop_lock(A.loop);
  b = A.pos < A.n;
  pw_thread_loop_unlock(A.loop);
  return b;
}

void audio_close(void)
{
  if (!A.loop) return;
  pw_thread_loop_stop(A.loop);
  pw_stream_destroy(A.stream);
  pw_thread_loop_destroy(A.loop);
  free(A.buf);
  memset(&A, 0, sizeof A);
  pw_deinit();
}

/* ------------------------------------------------------------------ */
/* WAV                                                                  */

static void le(FILE *f, unsigned v, int bytes)
{
  while (bytes--) { fputc(v & 0xff, f); v >>= 8; }
}

int wav_write(const char *path, const float *s, size_t n)
{
  FILE *f = fopen(path, "wb");
  size_t i;

  if (!f) return -1;
  fwrite("RIFF", 1, 4, f); le(f, 36 + n * 2, 4);
  fwrite("WAVEfmt ", 1, 8, f); le(f, 16, 4); le(f, 1, 2); le(f, 1, 2);
  le(f, AUDIO_RATE, 4); le(f, AUDIO_RATE * 2, 4); le(f, 2, 2); le(f, 16, 2);
  fwrite("data", 1, 4, f); le(f, n * 2, 4);
  for (i = 0; i < n; i++) le(f, (unsigned)(int)lrintf(s[i] * 32767) & 0xffff, 2);
  return fclose(f);
}
