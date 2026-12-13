/* fact28.c - fact 28 of doc/facts.txt, as text.
 *
 *   The largest difference between two of Earth's time zones is 26
 *   hours, from UTC-12 to UTC+14.
 *
 * Source: https://en.wikipedia.org/wiki/26_(number) ("The maximum time
 * difference between two time zones is 26 hours"); the two ends, UTC-12
 * and UTC+14, are as given in doc/facts.txt.
 *
 * A day is 24 hours, so a span of 26 hours means that for 2 hours of
 * every day the clocks at the two ends show dates two days apart, with
 * a third date in between: from 10:00 to 11:59 UTC it is already
 * tomorrow at UTC+14 (10 + 14 = 24) and still yesterday at UTC-12
 * (11:59 - 12 < 0). The program finds that by trying every minute.
 *
 *   ./fact28        show it: the span, and the dates in use at each hour
 *                   of the UTC day
 *   ./fact28 H      the local time and date at each whole-hour offset
 *                   from UTC-12 to UTC+14 when it is H:00 UTC (0 to 23)
 *   ./fact28 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEST -12
#define EAST 14
#define DAY (24 * 60)

/* the date at offset off hours when it is t minutes into the UTC day:
 * -1 the day before the UTC date, 0 the UTC date, 1 the day after */
static int date(int t, int off)
{
  int m = t + off * 60;
  return m < 0 ? -1 : m >= DAY ? 1 : 0;
}

/* how many dates are in use at minute t */
static int dates(int t)
{
  int seen[3] = { 0, 0, 0 }, off;
  for (off = WEST; off <= EAST; off++) seen[date(t, off) + 1] = 1;
  return seen[0] + seen[1] + seen[2];
}

static const char *word(int d) { return d < 0 ? "day before" : d > 0 ? "day after" : "UTC date"; }

static int check(void)
{
  int t, three = 0, first = -1;
  for (t = 0; t < DAY; t++) {
    int n = dates(t);
    if (n < 2) return 1;                        /* 26 > 24: never one date */
    if (n == 3) { three++; if (first < 0) first = t; }
    /* the same thing by hand: tomorrow in the east and yesterday in the west */
    if ((n == 3) != (t >= (24 - EAST) * 60 && t < -WEST * 60)) return 1;
  }
  return !(EAST - WEST == 26 && three == 120 && first == 10 * 60 && three == (EAST - WEST - 24) * 60);
}

static void hour(int h)
{
  int off;
  printf("at %02d:00 UTC, at each whole-hour offset from the west end to the east\n"
         "end (the UTC date is the date at UTC+0):\n\n", h);
  printf("  offset   local time   date\n");
  for (off = WEST; off <= EAST; off++) {
    int m = h * 60 + off * 60, d = date(h * 60, off);
    m = ((m % DAY) + DAY) % DAY;
    char name[8];
    snprintf(name, sizeof name, "UTC%+d", off);
    printf("  %-7s    %02d:00      %s\n", off ? name : "UTC", m / 60, word(d));
  }
  printf("\n%d date%s in use\n", dates(h * 60), dates(h * 60) > 1 ? "s" : "");
}

int main(int argc, char **argv)
{
  int t, from = -1, h = -1;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || v < 0 || v > 23) {
      fputs("usage: fact28 [-c] [H]   (H a UTC hour from 0 to 23)\n", stderr);
      return 2;
    }
    h = v;
  }
  printf("fact 28: the largest difference between two of Earth's time zones is 26\n"
         "hours, from UTC-12 to UTC+14\n\n"
         "(source: https://en.wikipedia.org/wiki/26_(number))\n\n");
  if (h >= 0) {
    hour(h);
    return 0;
  }

  printf("UTC+14 is %d hours ahead of UTC-12: %d - (%d) = %d\n\n", EAST - WEST, EAST, WEST,
         EAST - WEST);
  printf("a day is 24 hours, so for %d hours of each day the two ends are on dates two\n"
         "days apart, with a third date in between. The dates in use, hour by hour:\n\n",
         EAST - WEST - 24);
  printf("  UTC     at UTC-12          at UTC+14          dates\n");
  for (t = 0; t < DAY; t += 60) {
    int w = (t + WEST * 60 + DAY) % DAY, e = (t + EAST * 60) % DAY;
    printf("  %02d:00   %02d:00 %-10s   %02d:00 %-10s   %d%s\n", t / 60, w / 60, word(date(t, WEST)),
           e / 60, word(date(t, EAST)), dates(t), dates(t) == 3 ? "   <- three dates" : "");
  }
  printf("\ntrying every minute of the day:\n\n");
  for (t = 0; t <= DAY; t++) {
    int three = t < DAY && dates(t) == 3;
    if (three && from < 0) from = t;
    if (!three && from >= 0) {
      printf("  three dates are in use from %02d:%02d to %02d:%02d UTC, %d minutes = %d - 24 hours\n",
             from / 60, from % 60, (t - 1) / 60, (t - 1) % 60, t - from, EAST - WEST);
      from = -1;
    }
  }
  return 0;
}
