/* find26.c - look for 26, its multiples and the count in a stream of digits.
 *
 *   ./find26 [-m] [-q] < digits          ./find26 -c     ./find26 -h
 *
 * Reads base 10 digits in ASCII from stdin and nothing else: any other byte
 * is an error, exit status 1. The one exception is a single newline as the
 * very last byte, which is how text ends (./digits writes one).
 *
 * The index is the number of digits read so far, so the first digit has
 * index 1, and what is found at an index ends with that digit. Found are
 *
 *   26             the digits 2 and 6
 *   multiples      a multiple of 26 of 2 to 5 digits, 52 to 99996. Zeros in
 *                  front do not count: 052 is only 52. They may overlap.
 *   digits read    the last digits read spell the index itself, like 104
 *                  when its 4 is the 104th digit
 *
 * Each index with something to show gets one line. Every 26 after the first
 * also tells, about the 26 before it: how many digits were read since (the
 * new 26 included), how many are in the gap between the two, and the digital
 * sum of the gap. Lengths, sums and indexes that are multiples of 26 are
 * shown as such, and so is each gap longer than all before it.
 *
 * After the last digit comes a summary, next to what the same number of
 * random digits would give on average.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAXLEN    5                     /* longest multiple, in digits */
#define LIMIT     100000                /* 10^MAXLEN */
#define MULTIPLES ((LIMIT - 1) / 26)    /* 26 x 1 to 26 x 3846 */
#define TAIL      UINT64_C(100000000000000000)  /* 10^17 */

static const uint32_t pow10[MAXLEN + 1] = { 1, 10, 100, 1000, 10000, 100000 };

/* bit k is set when the last k digits of the entry are a multiple of 26
 * without a zero in front */
static unsigned char ends[LIMIT];

struct state {
  uint64_t n;                   /* digits read, the index */
  uint64_t sum;                 /* their digital sum */
  uint64_t tail;                /* the last 18 digits */
  uint64_t width;               /* 10^(number of digits in n) */
  uint32_t last5;

  uint64_t count26;             /* how many 26, and where */
  uint64_t first, last, no26;   /* the first, the last, the 26th */
  uint64_t last_sum;            /* digital sum up to the last one */
  uint64_t shortest, shortest_at, longest, longest_at;
  uint64_t sums26;              /* gaps with a sum of 26 x something */

  uint64_t by_len[MAXLEN + 1];  /* multiples by length, 26 included */
  uint64_t selves;              /* times the digits spelled the index */
  uint64_t self_last;
  unsigned char seen[MULTIPLES + 1];
  uint32_t nseen;
  uint64_t all_at;              /* index at which all had been seen */
};

/* what ends at the current index */
struct hit {
  int lens;                     /* bits as in ends[] */
  int self;
  int is26, again, record;
  uint64_t since, gap, gapsum;
};

static void setup(struct state *s)
{
  uint32_t v;
  int k;

  for (v = 0; v < LIMIT; v++)
    for (k = 2, ends[v] = 0; k <= MAXLEN; k++) {
      uint32_t x = v % pow10[k];
      if (x >= pow10[k - 1] && x % 26 == 0)
        ends[v] |= (unsigned char)(1 << k);
    }
  memset(s, 0, sizeof *s);
  s->width = 10;
}

/* take one digit; returns whether anything ends with it */
static int feed(struct state *s, unsigned d, struct hit *h)
{
  int k;

  s->n++;
  s->sum += d;
  s->tail = s->tail % TAIL * 10 + d;
  s->last5 = s->last5 % (LIMIT / 10) * 10 + d;
  if (s->n == s->width)
    s->width *= 10;

  h->lens = ends[s->last5];
  /* the last digit first, it settles nine out of ten */
  h->self = d == s->n % 10 && s->tail % s->width == s->n;
  if (!h->lens && !h->self)
    return 0;

  if (h->self) {
    s->selves++;
    s->self_last = s->n;
  }
  for (k = 2; k <= MAXLEN; k++)
    if (h->lens >> k & 1) {
      uint32_t m = s->last5 % pow10[k] / 26;
      s->by_len[k]++;
      if (!s->seen[m]) {
        s->seen[m] = 1;
        if (++s->nseen == MULTIPLES)
          s->all_at = s->n;
      }
    }

  h->is26 = s->last5 % 100 == 26;
  h->again = h->record = 0;
  if (h->is26) {
    if (s->count26++) {
      h->again = 1;
      h->since = s->n - s->last;
      h->gap = h->since - 2;
      h->gapsum = s->sum - s->last_sum - (2 + 6);
      if (h->gapsum && h->gapsum % 26 == 0)
        s->sums26++;
      if (s->count26 == 2 || h->gap < s->shortest) {
        s->shortest = h->gap;
        s->shortest_at = s->n;
      }
      if (s->count26 == 2 || h->gap > s->longest) {
        h->record = s->count26 > 2;
        s->longest = h->gap;
        s->longest_at = s->n;
      }
    } else {
      s->first = s->n;
    }
    if (s->count26 == 26)
      s->no26 = s->n;
    s->last = s->n;
    s->last_sum = s->sum;
  }
  return 1;
}

/* " = 26 x 3" after a number, when it is */
static void times26(uint64_t v)
{
  if (v && v % 26 == 0)
    printf(" = 26 x %" PRIu64, v / 26);
}

static void show(const struct state *s, const struct hit *h, int multiples)
{
  const char *sep = ": ";
  int lens = h->lens & ~(1 << 2);       /* 2 digits are 26, 52 or 78 */
  int k;

  if (h->lens >> 2 & 1 && !h->is26)
    lens |= 1 << 2;
  if (!multiples)
    lens = 0;
  if (!h->is26 && !h->self && !lens)
    return;

  printf("index %" PRIu64, s->n);
  if (h->is26) {
    times26(s->n);
    printf("%s26 (no. %" PRIu64 ")", sep, s->count26);
    sep = ", ";
  }
  for (k = 2; k <= MAXLEN; k++)
    if (lens >> k & 1) {
      uint32_t v = s->last5 % pow10[k];
      printf("%s%" PRIu32 " = 26 x %" PRIu32, sep, v, v / 26);
      sep = ", ";
    }
  if (h->self)
    printf("%s%" PRIu64 " = digits read", sep, s->n);
  if (h->again) {
    printf(" | %" PRIu64 " since the last 26, gap %" PRIu64, h->since, h->gap);
    times26(h->gap);
    printf(", digital sum %" PRIu64, h->gapsum);
    times26(h->gapsum);
    if (h->record)
      printf(", longest gap yet");
  }
  putchar('\n');
}

/* how often k given digits come up in n random ones, times how many there
 * are to choose from */
static double expected(uint64_t n, int k, double choices)
{
  return n < (uint64_t)k ? 0 : (double)(n - (uint64_t)k + 1) * choices / pow10[k];
}

static void summary(const struct state *s)
{
  double e = 0, lo, p;
  uint32_t m;
  int k;

  printf("\ndigits read    %" PRIu64, s->n);
  times26(s->n);
  printf(", digital sum %" PRIu64, s->sum);
  times26(s->sum);

  printf("\n26             %" PRIu64 " found, %.1f expected",
         s->count26, expected(s->n, 2, 1));
  if (s->count26)
    printf(", first at %" PRIu64 ", last at %" PRIu64, s->first, s->last);
  if (s->no26)
    printf(", 26th at %" PRIu64, s->no26);
  putchar('\n');

  if (s->count26 > 1) {
    printf("gaps           shortest %" PRIu64 " (before index %" PRIu64
           "), longest %" PRIu64 " (before index %" PRIu64 "), mean %.1f\n",
           s->shortest, s->shortest_at, s->longest, s->longest_at,
           (double)(s->last - s->first) / (double)(s->count26 - 1) - 2);
    printf("               %" PRIu64 " of %" PRIu64
           " have a digital sum that is a multiple of 26\n",
           s->sums26, s->count26 - 1);
  }

  for (k = 2; k <= MAXLEN; k++) {
    int choices = (int)((pow10[k] - 1) / 26 - (pow10[k - 1] - 1) / 26);
    printf("%-15s%d digits: %" PRIu64 " found, %.1f expected%s\n",
           k == 2 ? "multiples" : "", k, s->by_len[k],
           expected(s->n, k, choices), k == 2 ? " (26, 52 and 78)" : "");
  }
  printf("               %" PRIu32 " of the %d different ones seen",
         s->nseen, MULTIPLES);
  if (s->all_at) {
    printf(", the last at index %" PRIu64 "\n", s->all_at);
  } else {
    for (m = 1; s->seen[m]; m++)
      ;
    printf(", the smallest missing is %" PRIu32 "\n", m * 26);
  }

  /* an index of k digits is spelled with probability 1 in 10^k */
  for (lo = 1, p = 0.1; lo <= (double)s->n; lo *= 10, p /= 10) {
    double hi = lo * 10 - 1;
    e += ((hi < (double)s->n ? hi : (double)s->n) - lo + 1) * p;
  }
  printf("index          spelled by the digits %" PRIu64 "x, %.1f expected",
         s->selves, e);
  if (s->selves)
    printf(", last at %" PRIu64, s->self_last);
  putchar('\n');
}

static void finish(void)
{
  if (fflush(stdout) || ferror(stdout)) {
    perror("find26: write");
    exit(1);
  }
}

/* ---- the check: every hit against a slow search in the text itself ---- */

static int ends_with(const char *text, size_t n, const char *what)
{
  size_t k = strlen(what);

  return k <= n && !memcmp(text + n - k, what, k);
}

static int check_text(const char *text, size_t len)
{
  static struct state s;
  struct hit h;
  char num[32];
  size_t n, i, last = 0;

  setup(&s);
  for (n = 1; n <= len; n++) {
    int any = feed(&s, (unsigned)(text[n - 1] - '0'), &h);
    int lens = 0, self, is26, m;

    for (m = 1; m <= MULTIPLES; m++) {
      sprintf(num, "%d", 26 * m);
      if (ends_with(text, n, num))
        lens |= 1 << strlen(num);
    }
    sprintf(num, "%lu", (unsigned long)n);
    self = ends_with(text, n, num);
    is26 = ends_with(text, n, "26");
    if (any != (lens || self))
      goto bad;
    if (!any)
      continue;
    if (h.lens != lens || h.self != self || h.is26 != is26 ||
        h.again != (is26 && last))
      goto bad;
    if (is26) {
      uint64_t sum = 0;
      for (i = last; i < n - 2; i++)
        sum += (uint64_t)(text[i] - '0');
      if (last && (h.since != n - last || h.gap != n - 2 - last ||
                   h.gapsum != sum))
        goto bad;
      last = n;
    }
  }
  return 1;
bad:
  fprintf(stderr, "find26: check failed at index %lu\n", (unsigned long)n);
  return 0;
}

static int check(void)
{
  static char text[20000];
  uint32_t r = 26;
  size_t i;
  int round;

  if (!check_text("123456789", 9) || !check_text("26262600260", 11) ||
      !check_text("0260520078", 10))
    return 0;
  /* all ten digits, then only 0 1 2 6, where there is far more to find */
  for (round = 0; round < 2; round++) {
    for (i = 0; i < sizeof text; i++) {
      r = r * 1664525u + 1013904223u;
      text[i] = round ? "0126"[r >> 30] : (char)('0' + (r >> 16) % 10);
    }
    /* and the index itself written in here and there */
    for (i = 26; i < sizeof text; i += 1 + i / 2) {
      char num[32];
      int k = sprintf(num, "%lu", (unsigned long)i);
      memcpy(text + i - k, num, (size_t)k);
    }
    if (!check_text(text, sizeof text))
      return 0;
  }
  puts("find26: ok");
  return 1;
}

static void usage(FILE *to)
{
  fprintf(to,
          "usage: find26 [-m] [-q] < digits\n"
          "  -m   leave out the multiples 52 to 99996, they still count in the\n"
          "       summary\n"
          "  -q   only the summary\n"
          "  -c   check the search against a slow one\n"
          "  -h   show this\n"
          "Reads only the digits 0 to 9, and one newline at the very end.\n"
          "The index is the number of digits read, the first digit is 1.\n");
}

int main(int argc, char **argv)
{
  static struct state s;
  static unsigned char buf[1 << 16];
  struct hit h;
  int multiples = 1, quiet = 0, newline = 0, opt;

  while ((opt = getopt(argc, argv, "mqch")) != -1)
    switch (opt) {
    case 'm': multiples = 0; break;
    case 'q': quiet = 1; break;
    case 'c': return !check();
    case 'h': usage(stdout); return 0;
    default:  usage(stderr); return 1;
    }
  if (optind < argc) {
    usage(stderr);
    return 1;
  }

  setup(&s);
  for (;;) {
    ssize_t got = read(STDIN_FILENO, buf, sizeof buf), i;

    if (got < 0 && errno == EINTR)
      continue;
    if (got < 0) {
      finish();
      perror("find26: read");
      return 1;
    }
    if (got == 0)
      break;
    for (i = 0; i < got; i++) {
      unsigned d = buf[i] - (unsigned)'0';

      if (d > 9 || newline) {
        if (buf[i] == '\n' && !newline) {
          newline = 1;
          continue;
        }
        finish();
        if (newline)
          fprintf(stderr, "find26: more input after the newline that follows "
                  "digit %" PRIu64 "\n", s.n);
        else
          fprintf(stderr, "find26: byte %" PRIu64 " is not a digit (0x%02x)\n",
                  s.n + 1, buf[i]);
        return 1;
      }
      if (feed(&s, d, &h) && !quiet)
        show(&s, &h, multiples);
    }
    finish();                   /* so a slow stream shows its finds at once */
  }
  if (!s.n) {
    fprintf(stderr, "find26: no digits\n");
    return 1;
  }
  summary(&s);
  finish();
  return 0;
}
