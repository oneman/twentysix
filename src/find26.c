/* find26.c - look for 26 and other patterns in a stream of digits.
 *
 *   ./find26 [-m] [-q] < digits          ./find26 -c     ./find26 -h
 *
 * Reads base 10 digits in ASCII from stdin and nothing else: any other byte
 * is an error, exit status 1. The one exception is a single newline as the
 * very last byte, which is how text ends (./digits writes one).
 *
 * The first digit is at index 1. Each find is one line that begins with the
 * index of its first and last digit, "7-8: 26", and is written as soon as it
 * is complete. Found are
 *
 *   26         the digits 2 and 6. Every one after the first tells how many
 *              digits were read since the last one (the new 26 included),
 *              how many are in the gap between the two, and the digital sum
 *              of the gap.
 *   multiples  a multiple of 26 of 2 to 5 digits, 52 to 99996. Zeros in
 *              front do not count: 052 is only 52. They may overlap.
 *   indexes    digits that spell an index they are at: the one they start
 *              at, the one they end at or one they cross in between, like
 *              the 360 at 359-361 in pi; or the index right after them
 *   firsts     the first time each digit comes, the first double digit and
 *              each longer run of one digit, and the first 2, 3, 4 and 5
 *              digits to come a second time. When a first is at an index
 *              that is the value of another first it says so.
 *
 * The start and end written as one number may be a multiple of the digits
 * found between them: the first 26 in pi is at 7-8, and 78/26 = 3. Every 26,
 * multiple and first of two digits or more says so when it is, and also when
 * the quotient is what the stream begins with, as 3 is there.
 *
 * Whatever of 26 is itself a multiple of 26 is shown as such: gaps, digital
 * sums and the indexes of a 26 or a first.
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

enum { DIGIT, RUN, REPEAT };

/* the first digit, run or repeat of its kind */
struct first {
  int kind, len;                /* len digits, */
  uint64_t value;               /* which are these */
  uint64_t start, end;
  uint64_t before;              /* REPEAT: where the earlier one starts,
                                   DIGIT: how many digits have come */
};

#define MAXRUN    18                    /* longest run told apart */
#define MAXFIRSTS (10 + MAXRUN - 1 + MAXLEN - 1)
#define HEAD      18                    /* digits kept from the beginning */

typedef unsigned __int128 u128;

struct state {
  uint64_t n;                   /* digits read, the index */
  uint64_t sum;                 /* their digital sum */
  uint64_t tail;                /* the last 18 digits */
  uint64_t width;               /* 10^(number of digits in n) */
  int nwidth;                   /* number of digits in n */
  uint32_t last5, n5;           /* the last 5 digits, and those of n */

  uint64_t count26;             /* how many 26, and where they end */
  uint64_t first, last, no26;   /* the first, the last, the 26th */
  uint64_t last_sum;            /* digital sum up to the last one */
  uint64_t shortest, shortest_at, longest, longest_at;
  uint64_t sums26;              /* gaps with a sum of 26 x something */

  unsigned char head[HEAD];     /* the first digits */
  uint64_t joined;              /* 26s that divide their joined indexes, */
  uint64_t joined_head;         /* with a quotient the stream begins with */

  uint64_t by_len[MAXLEN + 1];  /* multiples by length, 26 included */
  uint64_t starts, crossed, stops, nexts; /* indexes spelled, by place */
  unsigned char seen[MULTIPLES + 1];
  uint32_t nseen;
  uint64_t all_at;              /* index at which all had been seen */

  struct first firsts[MAXFIRSTS];
  int nfirsts, ndigits;         /* ndigits: how many of the ten came */
  int digits_seen;              /* a bit for each */
  int run, longest_run;
  int repeated;                 /* a bit for each length that did */
};

/* where each group of 2 to 5 digits started, until one comes twice */
static uint64_t place[MAXLEN + 1][LIMIT];

/* what is complete at the current index */
struct hit {
  int lens;                     /* bits as in ends[] */
  int next;                     /* length of the index after, if spelled */
  int len, back;                /* length of an index spelled by the digits
                                   that are at it, 0 if none, and how many
                                   digits before the last one it is */
  int is26, again, record;
  uint64_t since, gap, gapsum;
  int newfirsts;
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
  memset(place, 0, sizeof place);
  s->width = 10;
  s->nwidth = 1;
}

/* Start and end written as one number, divided by the value found there; 0
 * when that leaves a remainder. *head tells whether the quotient is what the
 * stream begins with. Good for 10^17 digits. */
static u128 join(const struct state *s, uint64_t start, uint64_t end,
                 uint64_t value, int *head)
{
  unsigned char digit[40];
  u128 v = start, q;
  uint64_t p;
  int k = 0, i;

  *head = 0;
  if (!value)
    return 0;
  for (p = end; p; p /= 10)
    v *= 10;
  v += end;
  if (v % value)
    return 0;
  for (q = v / value; q; q /= 10)
    digit[k++] = (unsigned char)(q % 10);
  if (k <= HEAD && (uint64_t)k <= s->n) {
    for (i = 0; i < k && digit[k - 1 - i] == s->head[i]; i++)
      ;
    *head = i == k;
  }
  return v / value;
}

static void add_first(struct state *s, struct hit *h, int kind, int len,
                      uint64_t value, uint64_t before)
{
  struct first *f = &s->firsts[s->nfirsts++];

  f->kind = kind;
  f->len = len;
  f->value = value;
  f->start = s->n - (uint64_t)len + 1;
  f->end = s->n;
  f->before = before;
  h->newfirsts++;
}

static void find_firsts(struct state *s, unsigned d, struct hit *h)
{
  int k;

  s->run = s->n > 1 && s->last5 / 10 % 10 == d ? s->run + 1 : 1;
  if (!(s->digits_seen >> d & 1)) {
    s->digits_seen |= 1 << d;
    s->ndigits++;
    add_first(s, h, DIGIT, 1, d, (uint64_t)s->ndigits);
  }
  if (s->run > 1 && s->run > s->longest_run && s->run <= MAXRUN) {
    uint64_t v = 0;
    for (k = 0; k < s->run; k++)
      v = v * 10 + d;
    s->longest_run = s->run;
    add_first(s, h, RUN, s->run, v, 0);
  }
  if (s->repeated != (1 << (MAXLEN + 1)) - 4)
    for (k = 2; k <= MAXLEN && (uint64_t)k <= s->n; k++)
      if (!(s->repeated >> k & 1)) {
        uint32_t v = s->last5 % pow10[k];
        if (place[k][v]) {
          s->repeated |= 1 << k;
          add_first(s, h, REPEAT, k, v, place[k][v]);
        } else {
          place[k][v] = s->n - (uint64_t)k + 1;
        }
      }
}

/* Do the digits that end here spell the index of one of them? They are as
 * many as the index n has, or one less just after a power of ten. */
static void spells_index(const struct state *s, struct hit *h)
{
  uint64_t power = s->width;
  int k;

  h->len = h->back = 0;
  /* the last five digits settle nearly all, once an index has five */
  if (s->nwidth > MAXLEN + 1 &&
      (s->n5 + LIMIT - s->last5) % LIMIT >= (uint32_t)s->nwidth)
    return;
  for (k = s->nwidth; k >= s->nwidth - 1 && k > 0; k--, power /= 10) {
    uint64_t v = s->tail % power;
    if (v >= power / 10 && v <= s->n && s->n - v < (uint64_t)k) {
      h->len = k;
      h->back = (int)(s->n - v);
      return;
    }
  }
}

/* take one digit; returns whether it completes anything */
static int feed(struct state *s, unsigned d, struct hit *h)
{
  uint64_t before = s->tail;
  int k;

  s->n++;
  s->sum += d;
  s->tail = s->tail % TAIL * 10 + d;
  s->last5 = s->last5 % (LIMIT / 10) * 10 + d;
  s->n5 = s->n5 == LIMIT - 1 ? 0 : s->n5 + 1;
  if (s->n == s->width) {
    s->width *= 10;
    s->nwidth++;
  }
  if (s->n <= HEAD)
    s->head[s->n - 1] = (unsigned char)d;

  h->lens = ends[s->last5];
  h->newfirsts = 0;
  find_firsts(s, d, h);
  /* the last digit first, it settles nine out of ten */
  h->next = before % 10 == s->n % 10 && before % s->width == s->n
            ? s->nwidth : 0;
  spells_index(s, h);
  if (!h->lens && !h->len && !h->next && !h->newfirsts)
    return 0;

  if (h->len) {                 /* a single digit starts and ends at it */
    s->starts += h->back == h->len - 1;
    s->stops += h->back == 0;
    s->crossed += h->back && h->back < h->len - 1;
  }
  s->nexts += h->next != 0;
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
    if (join(s, s->n - 1, s->n, 26, &k)) {
      s->joined++;
      s->joined_head += k != 0;
    }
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

/* the marks for a find whose start or end is a multiple of 26 */
static void at26(uint64_t start, uint64_t end)
{
  if (start % 26 == 0 && start != end) {
    printf(", starts at %" PRIu64, start);
    if (start > 26)
      times26(start);
  }
  if (end % 26 == 0) {
    printf(start == end ? ", at %" PRIu64 : ", ends at %" PRIu64, end);
    if (end > 26)
      times26(end);
  }
}

static void put_range(uint64_t start, uint64_t end)
{
  if (start != end)
    printf("%" PRIu64 "-", start);
  printf("%" PRIu64, end);
}

static void put_big(u128 v)
{
  if (v >= 10)
    put_big(v / 10);
  putchar('0' + (int)(v % 10));
}

static void put_joined(const struct state *s, uint64_t start, uint64_t end,
                       uint64_t value)
{
  int head;
  u128 q = join(s, start, end, value, &head);

  if (!q)
    return;
  printf(", %" PRIu64 "%" PRIu64 "/%" PRIu64 " = ", start, end, value);
  put_big(q);
  if (head)
    printf(" as the stream begins");
}

static void put_name(const struct first *f)
{
  if (f->kind == DIGIT)
    printf("the first %" PRIu64, f->value);
  else if (f->kind == REPEAT)
    printf("the first %d digits to repeat", f->len);
  else if (f->len == 2)
    printf("the first double digit");
  else
    printf("the first %d in a row", f->len);
}

/* one digit is too little to call it a match, and neither is 05 a 5 */
static int is_index(const struct first *value, const struct first *of)
{
  uint64_t v = value->value;
  int k;

  if (value->len < 2 || (v != of->start && v != of->end))
    return 0;
  for (k = 1; k < value->len; k++)
    v /= 10;
  return v != 0;
}

/* firsts before f that have its index as their value, or the other way */
static void put_links(const struct state *s, const struct first *f)
{
  const struct first *g;

  for (g = s->firsts; g < f; g++) {
    if (is_index(g, f)) {
      printf(", %" PRIu64 " is also ", g->value);
      put_name(g);
    }
    if (is_index(f, g)) {
      printf(", %" PRIu64 " is where ", f->value);
      put_name(g);
      printf(f->value == g->end ? " ends" : " starts");
    }
  }
}

static void put_first(const struct state *s, const struct first *f)
{
  put_range(f->start, f->end);
  printf(": %0*" PRIu64 " = ", f->len, f->value);
  put_name(f);
  if (f->kind == DIGIT && f->before == 10)
    printf(", the last of the ten digits to come");
  if (f->kind == REPEAT) {
    printf(", before at ");
    put_range(f->before, f->before + (uint64_t)f->len - 1);
  }
  at26(f->start, f->end);
  if (f->len > 1)
    put_joined(s, f->start, f->end, f->value);
  put_links(s, f);
  putchar('\n');
}

static void put_index(uint64_t end, int len, uint64_t value)
{
  put_range(end - (uint64_t)len + 1, end);
  printf(": %" PRIu64 " = the index ", value);
  if (value > end)
    printf("right after it");
  else if (len == 1)
    printf("it is at");
  else if (value == end)
    printf("it ends at");
  else if (end - value == (uint64_t)len - 1)
    printf("it starts at");
  else
    printf("it crosses with digit %d of %d", len - (int)(end - value), len);
  putchar('\n');
}

static void show26(const struct state *s, const struct hit *h)
{
  put_range(s->n - 1, s->n);
  printf(": 26 (no. %" PRIu64 ")", s->count26);
  at26(s->n - 1, s->n);
  put_joined(s, s->n - 1, s->n, 26);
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

static void show(const struct state *s, const struct hit *h, int multiples)
{
  int k;

  if (h->next)
    put_index(s->n - 1, h->next, s->n);
  if (h->is26)
    show26(s, h);
  for (k = 2; multiples && k <= MAXLEN; k++)
    if (h->lens >> k & 1 && !(k == 2 && h->is26)) {
      uint32_t v = s->last5 % pow10[k];
      put_range(s->n - (uint64_t)k + 1, s->n);
      printf(": %" PRIu32 " = 26 x %" PRIu32, v, v / 26);
      put_joined(s, s->n - (uint64_t)k + 1, s->n, v);
      putchar('\n');
    }
  if (h->len)
    put_index(s->n, h->len, s->n - (uint64_t)h->back);
  for (k = s->nfirsts - h->newfirsts; k < s->nfirsts; k++)
    put_first(s, &s->firsts[k]);
}

/* how often k given digits come up in n random ones, times how many there
 * are to choose from */
static double expected(uint64_t n, int k, double choices)
{
  return n < (uint64_t)k ? 0 : (double)(n - (uint64_t)k + 1) * choices / pow10[k];
}

static void summary(const struct state *s)
{
  double e = 0, crossing = 0, lo, p;
  uint32_t m;
  int k;

  printf("\ndigits read    %" PRIu64, s->n);
  times26(s->n);
  printf(", digital sum %" PRIu64, s->sum);
  times26(s->sum);

  printf("\n26             %" PRIu64 " found, %.1f expected",
         s->count26, expected(s->n, 2, 1));
  if (s->count26)
    printf(", first at %" PRIu64 "-%" PRIu64 ", last at %" PRIu64 "-%" PRIu64,
           s->first - 1, s->first, s->last - 1, s->last);
  if (s->no26)
    printf(", 26th at %" PRIu64 "-%" PRIu64, s->no26 - 1, s->no26);
  putchar('\n');

  if (s->count26 > 1) {
    printf("gaps           shortest %" PRIu64 " (before the 26 at %" PRIu64
           "), longest %" PRIu64 " (before the 26 at %" PRIu64 "), mean %.1f\n",
           s->shortest, s->shortest_at - 1, s->longest, s->longest_at - 1,
           (double)(s->last - s->first) / (double)(s->count26 - 1) - 2);
    printf("               %" PRIu64 " of %" PRIu64
           " have a digital sum that is a multiple of 26\n",
           s->sums26, s->count26 - 1);
  }
  if (s->count26)
    printf("joined         %" PRIu64 " have a start and end that joined are a "
           "multiple of 26,\n               %" PRIu64
           " with a quotient that the stream begins with\n",
           s->joined, s->joined_head);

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
  for (k = 1, lo = 1, p = 0.1; lo <= (double)s->n; k++, lo *= 10, p /= 10) {
    double hi = lo * 10 - 1;
    double one = ((hi < (double)s->n ? hi : (double)s->n) - lo + 1) * p;
    e += one;
    if (k > 2)
      crossing += one * (k - 2);
  }
  printf("indexes        spelled where they start %" PRIu64 ", where they end %"
         PRIu64 ", right before %" PRIu64 ", %.1f of each expected\n"
         "               crossed by the digits that spell them %" PRIu64
         ", %.1f expected\n",
         s->starts, s->stops, s->nexts, e, s->crossed, crossing);

  puts("firsts");
  for (k = 0; k < s->nfirsts; k++) {
    const struct first *f = &s->firsts[k];
    printf("  ");
    put_first(s, f);
  }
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

static int check_text(const char *text, size_t size)
{
  static struct state s;
  struct hit h;
  char num[32];
  size_t n, i, last = 0;

  setup(&s);
  for (n = 1; n <= size; n++) {
    int any = feed(&s, (unsigned)(text[n - 1] - '0'), &h);
    int lens = 0, len = 0, back = 0, next, is26, k, b, m;

    for (m = 1; m <= MULTIPLES; m++) {
      sprintf(num, "%d", 26 * m);
      if (ends_with(text, n, num))
        lens |= 1 << strlen(num);
    }
    sprintf(num, "%lu", (unsigned long)n);
    next = ends_with(text, n - 1, num) ? (int)strlen(num) : 0;
    for (k = 1; k <= 5 && (size_t)k <= n; k++)
      for (b = 0; b < k; b++)
        if (sprintf(num, "%lu", (unsigned long)(n - (size_t)b)) == k &&
            ends_with(text, n, num)) {
          len = k;
          back = b;
        }
    is26 = ends_with(text, n, "26");
    if (any != (lens || len || next || h.newfirsts))
      goto bad;
    if (!any)
      continue;
    if (h.lens != lens || h.len != len || h.back != back ||
        h.next != next || h.is26 != is26 ||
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

/* the firsts in pi, as in facts 56 to 58 */
static int check_pi(void)
{
  static const struct first want[] = {
    { DIGIT, 1, 3, 1, 1, 1 },     { DIGIT, 1, 1, 2, 2, 2 },
    { DIGIT, 1, 4, 3, 3, 3 },     { DIGIT, 1, 5, 5, 5, 4 },
    { DIGIT, 1, 9, 6, 6, 5 },     { DIGIT, 1, 2, 7, 7, 6 },
    { DIGIT, 1, 6, 8, 8, 7 },     { DIGIT, 1, 8, 12, 12, 8 },
    { DIGIT, 1, 7, 14, 14, 9 },   { REPEAT, 2, 26, 22, 23, 7 },
    { RUN, 2, 33, 25, 26, 0 },    { DIGIT, 1, 0, 33, 33, 10 },
    { REPEAT, 3, 592, 62, 64, 5 },
  };
  static const char pi[] =
    "3141592653589793238462643383279502884197169399375105820974944592";
  static struct state s;
  struct hit h;
  size_t i, n = sizeof want / sizeof *want;
  int head;

  setup(&s);
  for (i = 0; pi[i]; i++)
    feed(&s, (unsigned)(pi[i] - '0'), &h);
  for (i = 0; i < n && i < (size_t)s.nfirsts; i++) {
    const struct first *f = &s.firsts[i], *w = &want[i];
    if (f->kind != w->kind || f->len != w->len || f->value != w->value ||
        f->start != w->start || f->end != w->end || f->before != w->before)
      break;
  }
  /* 78/26 = 3, and 3 is where pi begins */
  if (join(&s, 7, 8, 26, &head) != 3 || !head ||
      join(&s, 22, 23, 26, &head) || head)
    i = 0;
  if (i == n && s.nfirsts == (int)n && is_index(&s.firsts[10], &s.firsts[11]))
    return 1;
  fprintf(stderr, "find26: check failed on the firsts in pi\n");
  return 0;
}

static int check(void)
{
  static char text[20000];
  uint32_t r = 26;
  size_t i;
  int round;

  if (!check_text("123456789", 9) || !check_text("26262600260", 11) ||
      !check_text("0260520078", 10) || !check_pi())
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
