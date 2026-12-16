/* factreview.c - go through the facts about 26 one by one, keep or ban
 * each, then take the banned ones out and number the rest again.
 *
 *   ./factreview        show each fact of doc/facts.txt in turn and ask:
 *                       k keep, u ban as unremarkable, c ban as a
 *                       coincidence. w opens the fact's window (factNNx),
 *                       t pages the text program's output (factNN).
 *                       Left and right step without choosing, q quits.
 *                       Every choice is saved in doc/facts-review.txt at
 *                       once, so quitting and starting again carries on.
 *                       After the last fact it shows what will happen,
 *                       and a applies it.
 *   ./factreview N      start at fact N
 *   ./factreview -n     show what applying the saved choices would do,
 *                       and change nothing
 *   ./factreview -a     apply the saved choices (facts not looked at yet
 *                       are kept)
 *   ./factreview -k     check that no banned fact is back: exit 1 if the
 *                       first paragraph of one in doc/facts-banned.txt is
 *                       also in doc/facts.txt or doc/facts-candidates.txt
 *
 * Run it in the top folder (where the Makefile is). Applying:
 *
 *   1. adds each banned fact, word for word, to doc/facts-banned.txt
 *      with the date, why, and the number it had;
 *   2. takes it out of doc/facts.txt and numbers the rest 1, 2, 3, ...
 *      in the same order;
 *   3. deletes src/factNN.c and src/factNNx.c of each banned fact and
 *      renames the files of the facts that moved;
 *   4. rewrites the numbers everywhere else: factNN and factNNx, "fact
 *      N", "facts A to B" and lists like "facts 4 to 31, 43 and 47", in
 *      the Makefile, README.txt, doc/ and src/ (not reel.c), dropping the
 *      banned facts' Makefile rules and README lines;
 *   5. deletes the built programs whose number changed, so make builds
 *      them again, and doc/facts-review.txt.
 *
 * Anything left that names a banned fact by number (a cross-reference
 * like "(fact 57)", or a sentence about one) it cannot fix alone, so it
 * prints where each is. It does not touch git: look at git diff, then
 * git add -A and commit.
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define FACTS    "doc/facts.txt"
#define BANNED   "doc/facts-banned.txt"
#define CANDS    "doc/facts-candidates.txt"
#define CHOICES  "doc/facts-review.txt"
#define MAXF     99

enum { UNSEEN, KEEP, DULL, FLUKE };
static const char *choicename[] = { "unseen", "keep", "unremarkable", "coincidence" };

/* ---- growing strings ---- */

typedef struct { char *s; size_t n, cap; } buf;

static void put(buf *b, const char *s, size_t n)
{
  if (b->n + n + 1 > b->cap) {
    b->cap = (b->n + n + 1) * 2;
    b->s = realloc(b->s, b->cap);
    if (!b->s) { fputs("factreview: out of memory\n", stderr); exit(1); }
  }
  memcpy(b->s + b->n, s, n);
  b->n += n;
  b->s[b->n] = 0;
}

static void puts_(buf *b, const char *s) { put(b, s, strlen(s)); }

static void putf(buf *b, const char *fmt, ...)
{
  char tmp[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);
  puts_(b, tmp);
}

static char *readfile(const char *path, size_t *len)
{
  FILE *f = fopen(path, "rb");
  buf b = { 0 };
  char tmp[65536];
  size_t n;
  if (!f) return NULL;
  put(&b, "", 0);
  while ((n = fread(tmp, 1, sizeof tmp, f)) > 0) put(&b, tmp, n);
  fclose(f);
  if (len) *len = b.n;
  return b.s;
}

static int writefile(const char *path, const char *s, size_t n)
{
  FILE *f = fopen(path, "wb");
  if (!f || fwrite(s, 1, n, f) != n || fclose(f)) {
    fprintf(stderr, "factreview: cannot write %s: %s\n", path, strerror(errno));
    return -1;
  }
  return 0;
}

/* ---- doc/facts.txt ---- */

static char *ftext;                 /* the whole file */
static size_t flen;
static int nfact;                   /* facts 1 to nfact */
static size_t fstart[MAXF + 2];     /* fact i is ftext[fstart[i] .. fend[i]) */
static size_t fend[MAXF + 2];       /* (without the blank lines after it) */
static size_t ftrail;               /* what follows the facts ("26 in the OEIS") */
static char *fhead[MAXF + 2];       /* the first line of each, after "N. " */

static int blankline(const char *s, const char *end)
{
  for (; s < end && *s != '\n'; s++) if (*s != ' ' && *s != '\t' && *s != '\r') return 0;
  return 1;
}

static const char *eol(const char *s, const char *end)
{
  while (s < end && *s != '\n') s++;
  return s < end ? s + 1 : end;
}

/* "N. " at the start of a line: N, else 0 */
static int factnum(const char *s, const char *end)
{
  int v = 0, k = 0;
  while (s + k < end && isdigit((unsigned char)s[k]) && k < 3) v = v * 10 + s[k++] - '0';
  if (!k || s + k + 1 >= end || s[k] != '.' || s[k + 1] != ' ') return 0;
  return v;
}

static int loadfacts(void)
{
  const char *s, *end;
  int want = 1, i;
  ftext = readfile(FACTS, &flen);
  if (!ftext) {
    fprintf(stderr, "factreview: no %s here; run it in the twentysix folder\n", FACTS);
    return -1;
  }
  end = ftext + flen;
  ftrail = flen;
  for (s = ftext; s < end; s = eol(s, end)) {
    if (want <= MAXF && factnum(s, end) == want) {
      fstart[want] = fend[want] = s - ftext;
      want++;
    } else if (want > 1 && !blankline(s, end) && *s != ' ' && *s != '\t') {
      ftrail = s - ftext;
      break;
    }
    if (want > 1 && !blankline(s, end)) fend[want - 1] = eol(s, end) - ftext;
  }
  nfact = want - 1;
  if (!nfact) { fprintf(stderr, "factreview: no numbered facts in %s\n", FACTS); return -1; }
  fstart[nfact + 1] = ftrail;
  for (i = 1; i <= nfact; i++) {
    const char *a = ftext + fstart[i], *b = eol(a, end);
    while (*a != ' ') a++;
    a++;
    while (b > a && (b[-1] == '\n' || b[-1] == '\r')) b--;
    fhead[i] = strndup(a, b - a);
  }
  return 0;
}

/* ---- the choices, kept in doc/facts-review.txt ---- */

static int choice[MAXF + 2];

static void loadchoices(void)
{
  size_t len;
  char *t = readfile(CHOICES, &len), *line, *next;
  int dropped = 0;
  if (!t) return;
  for (line = t; *line; line = next) {
    char *nl = strchr(line, '\n'), *tab1, *tab2;
    int n, c;
    next = nl ? nl + 1 : line + strlen(line);
    if (nl) *nl = 0;
    if (*line == '#' || !*line) continue;
    tab1 = strchr(line, '\t');
    tab2 = tab1 ? strchr(tab1 + 1, '\t') : NULL;
    if (!tab2) continue;
    *tab1 = *tab2 = 0;
    n = atoi(line);
    for (c = KEEP; c <= FLUKE; c++) if (!strcmp(tab1 + 1, choicename[c])) break;
    if (n < 1 || n > nfact || c > FLUKE) continue;
    /* doc/facts.txt may have changed since: the fact must still read the same */
    if (strcmp(tab2 + 1, fhead[n])) { dropped++; continue; }
    choice[n] = c;
  }
  if (dropped)
    fprintf(stderr, "factreview: %d saved choice%s no longer match%s doc/facts.txt, left out\n",
            dropped, dropped == 1 ? "" : "s", dropped == 1 ? "es" : "");
  free(t);
}

static void savechoices(void)
{
  buf b = { 0 };
  int i;
  puts_(&b, "# factreview's choices so far: the fact's number, the choice and the\n"
            "# start of the fact. ./factreview -a bans and renumbers by these.\n");
  for (i = 1; i <= nfact; i++)
    if (choice[i]) putf(&b, "%d\t%s\t%s\n", i, choicename[choice[i]], fhead[i]);
  writefile(CHOICES, b.s, b.n);
  free(b.s);
}

/* ---- old number to new: map[i] is 0 for a banned fact ---- */

static int map[MAXF + 2], nold, nnew;

static void makemap(void)
{
  int i;
  nold = nfact;
  nnew = 0;
  for (i = 1; i <= nold; i++) map[i] = choice[i] == DULL || choice[i] == FLUKE ? 0 : ++nnew;
}

static int firstkept(int a, int b) { for (; a <= b; a++) if (map[a]) return a; return 0; }
static int lastkept(int a, int b) { for (; b >= a; b--) if (map[b]) return b; return 0; }

/* ---- what needs a person afterwards ---- */

static buf notes;

static int lineof(const char *s, const char *at)
{
  int n = 1;
  for (; s < at; s++) if (*s == '\n') n++;
  return n;
}

static void note(const char *path, const char *text, const char *at, const char *what)
{
  static char lastpath[512];
  static int lastline;
  const char *a = at, *b = at;
  int line = lineof(text, at);
  if (line == lastline && !strcmp(path, lastpath)) return;     /* once a line */
  lastline = line;
  snprintf(lastpath, sizeof lastpath, "%s", path);
  while (a > text && a[-1] != '\n') a--;
  b = eol(b, b + strlen(b));
  while (b > a && (b[-1] == '\n' || b[-1] == '\r')) b--;
  putf(&notes, "  %s:%d: %s\n      %.*s\n", path, line, what, (int)(b - a), a);
}

/* ---- rewriting the numbers in a file ---- */

/* skip spaces, and at most one line break (with a comment's " * "); the
 * number of characters skipped */
static size_t gap(const char *s)
{
  size_t k = 0;
  while (s[k] == ' ' || s[k] == '\t') k++;
  if (s[k] == '\n') {
    k++;
    while (s[k] == ' ' || s[k] == '\t') k++;
    if (s[k] == '*' && s[k + 1] == ' ') { k++; while (s[k] == ' ') k++; }
  }
  return k;
}

/* "word" after a gap of at least one space: the length through the word
 * and the gap after it, if a digit (or "fact" when fact) follows; else 0 */
static size_t joiner(const char *s, const char *word, int fact)
{
  size_t k = gap(s), w = strlen(word), k2;
  if (!k || strncmp(s + k, word, w)) return 0;
  k += w;
  k2 = gap(s + k);
  if (!k2) return 0;
  k += k2;
  if (fact) return !strncmp(s + k, "fact", 4) ? k : 0;
  return isdigit((unsigned char)s[k]) ? k : 0;
}

static int number(const char *s, size_t *len)
{
  int v = 0;
  size_t k = 0;
  while (isdigit((unsigned char)s[k]) && k < 4) v = v * 10 + s[k++] - '0';
  if (isdigit((unsigned char)s[k]) || isalpha((unsigned char)s[k])) return -1;
  *len = k;
  return k ? v : -1;
}

typedef struct {
  int a, b;           /* old numbers; b = a for one fact, -1 for "a on" */
  size_t pa, la;      /* where a is in the text */
  size_t pb, lb;      /* and b */
} item;

/* the facts an item still has: 0 if none, else new first and last */
static int newitem(const item *it, int *na, int *nb)
{
  int hi = it->b < 0 ? nold : it->b;
  int s = firstkept(it->a, hi), e = lastkept(it->a, hi);
  if (!s) return 0;
  *na = map[s];
  *nb = it->b < 0 ? -1 : map[e];
  return 1;
}

/* "fact 7", "facts 56 to 58", "Facts 4 to 31, 43, 44 and 47 to 55",
 * "facts 30 on" at s (s points at the f). Returns how much of the input
 * it used (0 if this is not one), with the new text in out. */
static size_t factlist(const char *path, const char *text, const char *s, buf *out)
{
  item it[32];
  int n = 0, i, same = 1, keep = 0, v;
  size_t k = 4, len, j, end;
  int plural = s[4] == 's';
  if (plural) k++;
  if (s[k] != ' ' || !isdigit((unsigned char)s[k + 1])) return 0;
  k++;
  for (;;) {
    if ((v = number(s + k, &len)) < 1 || v > nold) return 0;
    it[n].a = it[n].b = v;
    it[n].pa = it[n].pb = k;
    it[n].la = it[n].lb = len;
    k += len;
    if (s[k] == '-' && isdigit((unsigned char)s[k + 1])) j = 1;
    else j = joiner(s + k, "to", 0);
    if (j) {
      if ((v = number(s + k + j, &len)) < it[n].a || v > nold) return 0;
      it[n].b = v;
      it[n].pb = k + j;
      it[n].lb = len;
      k += j + len;
    } else if (s[k] == ' ' && !strncmp(s + k + 1, "on", 2) && !isalpha((unsigned char)s[k + 3])) {
      it[n].b = -1;
    }
    n++;
    if (n == 32) break;
    if (s[k] == ',' && (j = gap(s + k + 1)) && isdigit((unsigned char)s[k + 1 + j])) { k += 1 + j; continue; }
    if ((j = joiner(s + k, "and", 0))) { k += j; continue; }
    break;
  }
  end = k;

  for (i = 0; i < n; i++) {
    int na, nb;
    if (!newitem(&it[i], &na, &nb)) { same = 0; continue; }
    keep++;
    if (it[i].b > it[i].a && nb == na) same = 0;    /* a range down to one */
  }
  if (!keep) {
    note(path, text, s, n == 1 && it[0].b == it[0].a ? "names a banned fact" : "names only banned facts");
    put(out, s, end);
    return end;
  }
  if (same) {           /* the same shape: change only the numbers */
    size_t at = 0;
    for (i = 0; i < n; i++) {
      int na, nb;
      newitem(&it[i], &na, &nb);
      put(out, s + at, it[i].pa - at);
      putf(out, "%d", na);
      at = it[i].pa + it[i].la;
      if (it[i].b > it[i].a) {
        put(out, s + at, it[i].pb - at);
        putf(out, "%d", nb);
        at = it[i].pb + it[i].lb;
      }
    }
    put(out, s + at, end - at);
    return end;
  }
  /* some went: write the list out again */
  {
    buf b = { 0 };
    const char *nl = memchr(s, '\n', end), *sp;
    int many = keep > 1;
    for (i = 0; i < n; i++) {
      int na, nb;
      if (newitem(&it[i], &na, &nb) && nb != na) many = 1;
    }
    put(&b, s, 4);      /* Fact or fact */
    if (many) puts_(&b, "s");
    for (i = 0, j = 0; i < n; i++) {
      int na, nb;
      if (!newitem(&it[i], &na, &nb)) continue;
      puts_(&b, j == 0 ? " " : j == (size_t)keep - 1 ? " and " : ", ");
      j++;
      if (nb < 0 || nb == na) putf(&b, "%d", na);
      else putf(&b, "%d to %d", na, nb);
    }
    /* the list went over a line break: keep the break, at its last space */
    if (nl && (sp = strrchr(b.s, ' '))) {
      const char *e = nl + 1;
      while (*e == ' ' || *e == '\t') e++;
      if (*e == '*' && e[1] == ' ') e++;
      while (*e == ' ') e++;
      put(out, b.s, sp - b.s);
      put(out, nl, e - nl);
      puts_(out, sp + 1);
    } else put(out, b.s, b.n);
    free(b.s);
  }
  return end;
}

/* factNN or factNNx at s, or a range factAA to factBB (or factAA..factBB) */
static size_t facttoken(const char *path, const char *text, const char *s, buf *out)
{
  int a, b, na, nb;
  size_t k = 4, ka, kb = 0, j = 0, end;
  int xa, xb = 0;
  if (!isdigit((unsigned char)s[4]) || !isdigit((unsigned char)s[5]) || isdigit((unsigned char)s[6]))
    return 0;
  a = (s[4] - '0') * 10 + s[5] - '0';
  if (a < 1 || a > nold) return 0;
  ka = 6;
  xa = s[6] == 'x';
  k = ka + xa;
  b = a;
  if (!strncmp(s + k, "..fact", 6)) j = 2;
  else j = joiner(s + k, "to", 1);
  if (j && isdigit((unsigned char)s[k + j + 4]) && isdigit((unsigned char)s[k + j + 5]) &&
      !isdigit((unsigned char)s[k + j + 6])) {
    int v = (s[k + j + 4] - '0') * 10 + s[k + j + 5] - '0';
    if (v > a && v <= nold) {
      b = v;
      kb = k + j;
      xb = s[kb + 6] == 'x';
      k = kb + 6 + xb;
    }
  }
  end = k;
  if (b == a) {
    if (!map[a]) { note(path, text, s, "names a banned fact"); put(out, s, end); return end; }
    putf(out, "%.4s%02d", s, map[a]);
    put(out, s + ka, end - ka);
    return end;
  }
  na = firstkept(a, b);
  nb = lastkept(a, b);
  if (!na) { note(path, text, s, "names only banned facts"); put(out, s, end); return end; }
  na = map[na];
  nb = map[nb];
  if (na == nb) {
    putf(out, "%.4s%02d%s", s, na, xa ? "x" : "");
    return end;
  }
  putf(out, "%.4s%02d", s, na);
  put(out, s + ka, kb - ka);
  putf(out, "%.4s%02d", s + kb, nb);
  put(out, s + kb + 6, end - kb - 6);
  return end;
}

/* every fact number in text */
static char *renumber(const char *path, const char *text, size_t *outlen)
{
  buf out = { 0 };
  const char *s = text;
  put(&out, "", 0);
  while (*s) {
    size_t used = 0;
    int boundary = s == text || !isalnum((unsigned char)s[-1]);
    if (boundary && (*s == 'f' || *s == 'F') && !strncmp(s + 1, "act", 3)) {
      used = facttoken(path, text, s, &out);
      if (!used) used = factlist(path, text, s, &out);
    } else if (boundary && isdigit((unsigned char)*s)) {
      /* "lists 58 facts about 26" */
      size_t len;
      int v = number(s, &len);
      if (v == nold && !strncmp(s + len, " facts about 26", 15)) {
        putf(&out, "%d", nnew);
        used = len;
      } else {
        while (isdigit((unsigned char)s[used])) used++;
        put(&out, s, used);
      }
    }
    if (!used) { put(&out, s, 1); used = 1; }
    s += used;
  }
  *outlen = out.n;
  return out.s;
}

/* a banned factNN or factNNx at s? its length, else 0 */
static size_t bannednum(const char *s)
{
  int a;
  if (strncmp(s, "fact", 4) || !isdigit((unsigned char)s[4]) || !isdigit((unsigned char)s[5]) ||
      isalnum((unsigned char)s[6 + (s[6] == 'x')]))
    return 0;
  a = (s[4] - '0') * 10 + s[5] - '0';
  if (a < 1 || a > nold || map[a]) return 0;
  return 6 + (s[6] == 'x');
}

/* the same as a name on its own, not part of a path like src/fact02.c */
static size_t bannedname(const char *line, const char *s)
{
  if (s > line && (isalnum((unsigned char)s[-1]) || s[-1] == '/' || s[-1] == '.')) return 0;
  return bannednum(s);
}

/* the Makefile: drop the banned facts from lists and their rules */
static char *makefile(const char *text)
{
  buf out = { 0 };
  const char *s = text, *end = text + strlen(text);
  int prevcont = 0, skipping = 0;
  put(&out, "", 0);
  while (s < end) {
    const char *e = eol(s, end), *p;
    buf line = { 0 };
    int cont, wasempty, isempty, hadname = 0;
    size_t n;
    if (skipping && *s == '\t') { s = e; continue; }    /* the recipe of a dropped rule */
    if (skipping && blankline(s, end) && (out.n == 0 || out.s[out.n - 1] == '\n') &&
        (out.n < 2 || out.s[out.n - 2] == '\n')) { s = e; skipping = 0; continue; }
    skipping = 0;
    put(&line, "", 0);
    if (*s == '\t' || *s == '#') put(&line, s, e - s);
    else for (p = s; p < e; ) {
      if ((n = bannedname(s, p))) {
        hadname = 1;
        p += n;
        if (*p == ' ' || *p == '\t') while (*p == ' ' || *p == '\t') p++;
        else {      /* the last name before ":" or the line's end: drop the space before it */
          while (line.n && line.s[line.n - 1] == ' ') line.n--;
          line.s[line.n] = 0;
        }
      } else put(&line, p++, 1);
    }
    cont = e - s >= 2 && e[-1] == '\n' && e[-2] == '\\';
    for (p = line.s; *p == ' ' || *p == '\t'; p++) ;
    wasempty = blankline(s, end);
    isempty = !*p || *p == '\n' || (*p == '\\' && (p[1] == '\n' || !p[1]));
    if (hadname && !prevcont && *p == ':') {             /* a rule with no target left */
      skipping = 1;
      prevcont = cont;
      s = e;
      free(line.s);
      continue;
    }
    if (hadname && isempty && !wasempty) {                /* a list line all banned */
      if (!cont && out.n >= 2 && out.s[out.n - 2] == '\\') {
        out.n -= 2;
        while (out.n && out.s[out.n - 1] == ' ') out.n--;
        put(&out, "\n", 1);
      }
      prevcont = cont;
      s = e;
      free(line.s);
      continue;
    }
    put(&out, line.s, line.n);
    free(line.s);
    prevcont = cont;
    s = e;
  }
  return out.s;
}

/* README.txt: drop the banned facts' lines in its lists */
static char *readme(const char *text)
{
  buf out = { 0 };
  const char *s = text, *end = text + strlen(text);
  put(&out, "", 0);
  for (; s < end; s = eol(s, end)) {
    const char *p = s;
    size_t n;
    if (*p == ' ') {
      while (*p == ' ') p++;
      if (!strncmp(p, "./", 2)) p += 2;
      if ((n = bannednum(p)) && p[n] == ' ') {
        const char *q = p + n;
        while (*q == ' ') q++;
        if ((p > s + 1 && p[-1] == '/' && !strncmp(q, "./fact", 6)) || !strncmp(q, "N ", 2)) continue;
      }
    }
    put(&out, s, eol(s, end) - s);
  }
  return out.s;
}

/* ---- doc/facts.txt, renumbered ---- */

static size_t numlen(int v) { return v >= 100 ? 3 : v >= 10 ? 2 : 1; }

static void putfact(buf *b, int old, int new)
{
  const char *s = ftext + fstart[old], *end = ftext + fend[old];
  size_t w0 = numlen(old) + 2, w1 = numlen(new) + 2;
  int head = 1;
  putf(b, "%d. ", new);
  s += w0;
  /* the first paragraph is indented to its number */
  while (s < end) {
    const char *e = eol(s, end);
    put(b, s, e - s);
    s = e;
    if (s < end && blankline(s, end)) head = 0;
    if (head && s < end && w1 < w0 && !strncmp(s, "        ", w0)) s += w0 - w1;
  }
}

static char *newfacts(size_t *len)
{
  buf b = { 0 };
  int i, prev = 0;
  put(&b, ftext, fstart[1]);
  for (i = 1; i <= nold; i++) {
    if (!map[i]) continue;
    if (prev) put(&b, ftext + fend[prev], fstart[prev + 1] - fend[prev]);
    putfact(&b, i, map[i]);
    prev = i;
  }
  put(&b, ftext + fend[nold], flen - fend[nold]);
  *len = b.n;
  return b.s;
}

static char *bannedtext(size_t *len)
{
  size_t n;
  char *old = readfile(BANNED, &n), day[16];
  buf b = { 0 };
  time_t t = time(NULL);
  int i;
  strftime(day, sizeof day, "%Y-%m-%d", localtime(&t));
  if (old) put(&b, old, n);
  else puts_(&b,
    "Banned facts about 26\n"
    "=====================\n"
    "\n"
    "Facts Ryan took out of doc/facts.txt with factreview because he found\n"
    "them unremarkable or a coincidence. Never add any of them again, as a\n"
    "numbered fact or as a candidate in doc/facts-candidates.txt, in these\n"
    "words or in others. ./factreview -k (and make check-facts) fails if\n"
    "the first paragraph of one comes back word for word.\n"
    "\n"
    "Each is kept as it was, under the day it was banned, why, and the\n"
    "number it had then (the facts after it moved up to fill the gap, so\n"
    "the numbers in its text are the old ones).\n");
  for (i = 1; i <= nold; i++) {
    if (map[i]) continue;
    putf(&b, "\n\n%s, %s, was fact %d (src/fact%02d.c, src/fact%02dx.c)\n\n",
         day, choicename[choice[i]], i, i, i);
    put(&b, ftext + fstart[i], fend[i] - fstart[i]);
  }
  free(old);
  *len = b.n;
  return b.s;
}

/* ---- applying ---- */

typedef struct { char *path, *from; char *text; size_t len; } change;
static change ch[1024];
static int nch;

static void addchange(const char *path, const char *from, char *text, size_t len)
{
  if (nch == 1024) { fputs("factreview: too many files\n", stderr); exit(1); }
  ch[nch].path = strdup(path);
  ch[nch].from = from ? strdup(from) : NULL;
  ch[nch].text = text;
  ch[nch].len = len;
  nch++;
}

/* is path src/factNN.c or src/factNNx.c? NN, else 0 */
static int factfile(const char *name)
{
  int a;
  if (strncmp(name, "fact", 4) || !isdigit((unsigned char)name[4]) || !isdigit((unsigned char)name[5]))
    return 0;
  a = (name[4] - '0') * 10 + name[5] - '0';
  if (strcmp(name + 6, ".c") && strcmp(name + 6, "x.c")) return 0;
  return a;
}

static int cmpstr(const void *a, const void *b) { return strcmp(*(char **)a, *(char **)b); }

/* rewrite one file (dir/name); for a fact source, under its new name */
static void dofile(const char *dir, const char *name)
{
  char path[512], to[512];
  size_t len, outlen;
  char *text, *t2 = NULL, *out;
  int a = !strcmp(dir, "src") ? factfile(name) : 0;
  snprintf(path, sizeof path, "%s%s%s", dir, *dir ? "/" : "", name);
  if (a > nold) return;
  if (a && !map[a]) return;                         /* removed below */
  if (!(text = readfile(path, &len)) || memchr(text, 0, len)) { free(text); return; }
  if (!strcmp(path, "Makefile")) t2 = makefile(text);
  else if (!strcmp(path, "README.txt")) t2 = readme(text);
  if (a) snprintf(to, sizeof to, "src/fact%02d%s", map[a], name + 6);
  else snprintf(to, sizeof to, "%s", path);
  out = renumber(to, t2 ? t2 : text, &outlen);
  if (a && map[a] != a) {
    addchange(to, path, out, outlen);
  } else if (outlen != len || memcmp(out, text, len)) {
    addchange(path, NULL, out, outlen);
  } else free(out);
  free(text);
  free(t2);
}

static void dodir(const char *dir)
{
  DIR *d = opendir(dir);
  struct dirent *e;
  char *names[1024];
  int n = 0, i;
  if (!d) return;
  while ((e = readdir(d)) && n < 1024) {
    char path[512];
    struct stat st;
    snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    if (e->d_name[0] == '.' || stat(path, &st) || !S_ISREG(st.st_mode)) continue;
    if (!strcmp(dir, "src") && (!strcmp(e->d_name, "reel.c") || !strcmp(e->d_name, "factreview.c")))
      continue;
    if (!strcmp(dir, "doc") && (!strcmp(e->d_name, "facts.txt") || !strcmp(e->d_name, "facts-banned.txt") ||
                                !strcmp(e->d_name, "facts-review.txt")))
      continue;
    names[n++] = strdup(e->d_name);
  }
  closedir(d);
  qsort(names, n, sizeof *names, cmpstr);   /* src: ascending fact numbers */
  for (i = 0; i < n; i++) { dofile(dir, names[i]); free(names[i]); }
}

/* headers a banned fact included that nothing else will now */
static void orphans(void)
{
  DIR *d = opendir("src");
  struct dirent *e;
  int i, j;
  if (!d) return;
  while ((e = readdir(d))) {
    char inc[300], path[512];
    int used = 0, banned = 0;
    size_t n = strlen(e->d_name);
    if (n < 3 || strcmp(e->d_name + n - 2, ".h")) continue;
    snprintf(inc, sizeof inc, "\"%s\"", e->d_name);
    for (i = 1; i <= nold && !used; i++) {
      for (j = 0; j < 2; j++) {
        char *t;
        snprintf(path, sizeof path, "src/fact%02d%s.c", i, j ? "x" : "");
        if (!(t = readfile(path, NULL))) continue;
        if (strstr(t, inc)) { if (map[i]) used = 1; else banned = 1; }
        free(t);
      }
    }
    if (banned && !used) {
      /* and nothing but fact programs used it */
      DIR *d2 = opendir("src");
      struct dirent *f;
      while (d2 && (f = readdir(d2)) && !used) {
        char *t;
        size_t m = strlen(f->d_name);
        /* its own .c (primegap.c for primegap.h) does not count */
        if (factfile(f->d_name) || f->d_name[0] == '.' ||
            (m == n && !strncmp(f->d_name, e->d_name, n - 1))) continue;
        snprintf(path, sizeof path, "src/%s", f->d_name);
        if ((t = readfile(path, NULL))) { if (strstr(t, inc)) used = 1; free(t); }
      }
      if (d2) closedir(d2);
      if (!used) {
        char twin[300];
        snprintf(twin, sizeof twin, "src/%.*sc", (int)n - 1, e->d_name);
        putf(&notes, "  src/%s%s%s: only banned facts used it; it can go\n", e->d_name,
             access(twin, F_OK) ? "" : " and ", access(twin, F_OK) ? "" : twin);
      }
    }
  }
  closedir(d);
}

static void showplan(void)
{
  int i, k = 0;
  printf("%d facts, %d kept, %d banned:\n\n", nold, nnew, nold - nnew);
  for (i = 1; i <= nold; i++) {
    if (map[i]) continue;
    printf("  ban fact %d (%s): %s\n", i, choicename[choice[i]], fhead[i]);
    k++;
  }
  if (!k) { printf("  none, so nothing changes\n"); return; }
  printf("\nthe rest are numbered again:");
  for (i = 1, k = 0; i <= nold; i++)
    if (map[i] && map[i] != i) printf("%s%d->%d", k++ % 10 ? " " : "\n  ", i, map[i]);
  printf("\n");
}

static int apply(int dry)
{
  int i, err = 0;
  size_t len;
  char *t;
  makemap();
  showplan();
  if (nnew == nold) return 0;
  nch = 0;
  notes.n = 0;

  t = bannedtext(&len);
  addchange(BANNED, NULL, t, len);
  t = newfacts(&len);
  {
    size_t outlen;
    char *out = renumber(FACTS, t, &outlen);
    free(t);
    addchange(FACTS, NULL, out, outlen);
  }
  dofile("", "Makefile");
  dofile("", "README.txt");
  dodir("doc");
  dodir("src");
  dodir("tools");
  orphans();

  printf("\n%s:\n", dry ? "would change" : "changing");
  for (i = 0; i < nch; i++) {
    if (ch[i].from) printf("  %s -> %s\n", ch[i].from, ch[i].path);
    else printf("  %s\n", ch[i].path);
  }
  for (i = 1; i <= nold; i++)
    if (!map[i]) printf("  delete src/fact%02d.c src/fact%02dx.c\n", i, i);
  if (notes.n) {
    printf("\nstill naming a banned fact (look at these by hand):\n%s", notes.s);
  }
  if (dry) return 0;

  /* the banned facts' sources go first, then the rest move down in order */
  for (i = 1; i <= nold; i++) {
    char p[64];
    if (map[i]) continue;
    snprintf(p, sizeof p, "src/fact%02d.c", i);
    unlink(p);
    snprintf(p, sizeof p, "src/fact%02dx.c", i);
    unlink(p);
  }
  for (i = 0; i < nch; i++) {
    if (writefile(ch[i].path, ch[i].text, ch[i].len)) { err = 1; continue; }
    if (ch[i].from && strcmp(ch[i].from, ch[i].path)) unlink(ch[i].from);
  }
  /* built programs whose number now means another fact */
  for (i = 1; i <= nold; i++) {
    char p[32];
    if (map[i] == i) continue;
    snprintf(p, sizeof p, "fact%02d", i);
    unlink(p);
    snprintf(p, sizeof p, "fact%02dx", i);
    unlink(p);
  }
  unlink(CHOICES);
  printf("\ndone: %d facts now. Look at git diff, then make check-facts, git add -A\n"
         "and commit.\n", nnew);
  return err;
}

/* ---- -k: no banned fact is back ---- */

/* the first paragraph without its label, lower case, letters and digits */
static char *squash(const char *s, const char *end)
{
  buf b = { 0 };
  const char *p = s;
  put(&b, "", 0);
  while (p < end && (isalnum((unsigned char)*p))) p++;
  if (p < end && *p == '.') s = p + 1;
  for (; s < end; s = eol(s, end)) {
    const char *e = eol(s, end);
    if (blankline(s, end)) break;
    for (p = s; p < e; p++) if (isalnum((unsigned char)*p)) {
      char c = tolower((unsigned char)*p);
      put(&b, &c, 1);
    }
  }
  return b.s;
}

/* a label like "13. ", "pc1. " or "a. " at the start of a line */
static int labelled(const char *s, const char *end)
{
  const char *p = s;
  while (p < end && isalnum((unsigned char)*p)) p++;
  return p > s && p - s <= 6 && p + 1 < end && p[0] == '.' && p[1] == ' ';
}

static int check(void)
{
  size_t blen, n;
  char *ban = readfile(BANNED, &blen), *files[2] = { FACTS, CANDS };
  const char *s, *end;
  int f, bad = 0;
  if (!ban) return 0;          /* nothing banned yet */
  for (s = ban, end = ban + blen; s < end; s = eol(s, end)) {
    char *key;
    if (!labelled(s, end)) continue;
    key = squash(s, end);
    for (f = 0; f < 2; f++) {
      char *t = readfile(files[f], &n);
      const char *u, *tend;
      if (!t) continue;
      for (u = t, tend = t + n; u < tend; u = eol(u, tend)) {
        char *k2;
        if (!labelled(u, tend)) continue;
        k2 = squash(u, tend);
        if (!strcmp(k2, key)) {
          const char *e = eol(u, tend);
          fprintf(stderr, "%s:%d: banned fact is back: %.*s", files[f], lineof(t, u), (int)(e - u), u);
          bad = 1;
        }
        free(k2);
      }
      free(t);
    }
    free(key);
  }
  free(ban);
  return bad;
}

/* ---- the terminal ---- */

static char status[160];            /* a line under the keys, once */
static struct termios saved;
static int raw, tty;
static pid_t win;

static void closewin(void)
{
  if (win > 0) { kill(-win, SIGTERM); kill(win, SIGTERM); waitpid(win, NULL, 0); }
  win = 0;
}

static void cooked(void)
{
  if (raw) { tcsetattr(0, TCSAFLUSH, &saved); raw = 0; }
}

static void rawmode(void)
{
  struct termios t;
  if (!tty || raw) return;
  tcgetattr(0, &saved);
  t = saved;
  t.c_lflag &= ~(ICANON | ECHO);
  t.c_cc[VMIN] = 1;
  t.c_cc[VTIME] = 0;
  tcsetattr(0, TCSAFLUSH, &t);
  raw = 1;
}

static void bye(void) { closewin(); cooked(); }
static void onsig(int sig) { bye(); signal(sig, SIG_DFL); raise(sig); }

enum { K_LEFT = 256, K_RIGHT, K_EOF };

static int key(void)
{
  unsigned char c;
  for (;;) {
    if (read(0, &c, 1) != 1) return K_EOF;
    if (!tty && isspace(c)) continue;      /* from a file: one letter a choice */
    break;
  }
  if (c == 27) {
    unsigned char seq[2];
    if (read(0, &seq[0], 1) == 1 && seq[0] == '[' && read(0, &seq[1], 1) == 1) {
      if (seq[1] == 'D') return K_LEFT;
      if (seq[1] == 'C') return K_RIGHT;
    }
    return 0;
  }
  return c;
}

static void openwin(int i)
{
  char prog[32];
  closewin();
  snprintf(prog, sizeof prog, "./fact%02dx", i);
  if (access(prog, X_OK)) { snprintf(status, sizeof status, "%s is not built: make facts", prog + 2); return; }
  snprintf(status, sizeof status, "%s is open; click back here to choose", prog + 2);
  if ((win = fork()) == 0) {
    int null = open("/dev/null", O_RDWR);
    setpgid(0, 0);
    if (null >= 0) { dup2(null, 0); dup2(null, 1); dup2(null, 2); }
    execl(prog, prog, (char *)NULL);
    _exit(127);
  }
}

static void pagetext(int i)
{
  char cmd[128];
  const char *pager = getenv("PAGER");
  snprintf(cmd, sizeof cmd, "./fact%02d", i);
  if (access(cmd, X_OK)) { snprintf(status, sizeof status, "%s is not built: make facts", cmd + 2); return; }
  snprintf(cmd, sizeof cmd, "./fact%02d | %s", i, pager && *pager ? pager : "less");
  cooked();
  if (system(cmd) == -1) perror("factreview");
  rawmode();
}

static void counts(int *kept, int *banned, int *left)
{
  int i;
  *kept = *banned = *left = 0;
  for (i = 1; i <= nfact; i++) {
    if (choice[i] == KEEP) ++*kept;
    else if (choice[i]) ++*banned;
    else ++*left;
  }
}

static void showfact(int i)
{
  int kept, banned, left;
  counts(&kept, &banned, &left);
  if (tty) printf("\033[H\033[2J");
  else printf("\n");
  printf("fact %d of %d        kept %d, banned %d, %d to go\n", i, nfact, kept, banned, left);
  if (choice[i]) printf("chosen: %s\n", choicename[choice[i]]);
  printf("\n%.*s\n", (int)(fend[i] - fstart[i]), ftext + fstart[i]);
  printf("k keep   u ban: unremarkable   c ban: coincidence   w window   t text\n"
         "left and right step   q quit (choices are saved)\n");
  if (*status) printf("\n%s\n", status);
  *status = 0;
  fflush(stdout);
}

static void showend(void)
{
  int kept, banned, left;
  counts(&kept, &banned, &left);
  if (tty) printf("\033[H\033[2J");
  else printf("\n");
  makemap();
  showplan();
  if (left) printf("\n%d not looked at yet; they stay.\n", left);
  printf("\n%s   left go back   q quit (choices are saved)\n",
         banned ? "a apply: ban them and number the rest again" : "nothing to ban");
  fflush(stdout);
}

static int review(int at)
{
  int i = at, c;
  tty = isatty(0) && isatty(1);
  atexit(bye);
  signal(SIGINT, onsig);
  signal(SIGTERM, onsig);
  rawmode();
  for (;;) {
    if (i > nfact) showend();
    else showfact(i);
    c = key();
    if (c == 'q' || c == K_EOF || c == 3) break;
    if (c == K_LEFT || c == 'p' || c == 127 || c == 8) {
      if (i > 1) { closewin(); i--; }
      continue;
    }
    if (i > nfact) {
      int kept, banned, left;
      counts(&kept, &banned, &left);
      if (c == 'a' && banned) {
        closewin();
        cooked();
        if (tty) printf("\033[H\033[2J");
        return apply(0);
      }
      continue;
    }
    if (c == K_RIGHT || c == ' ' || c == '.') { closewin(); i++; continue; }
    if (c == 'w') { openwin(i); continue; }
    if (c == 't') { pagetext(i); continue; }
    if (c == 'k' || c == 'u' || c == 'c') {
      choice[i] = c == 'k' ? KEEP : c == 'u' ? DULL : FLUKE;
      savechoices();
      closewin();
      i++;
      /* past the end straight away when the rest are chosen already */
      continue;
    }
  }
  closewin();
  cooked();
  if (tty) printf("\033[H\033[2J");
  {
    int kept, banned, left;
    counts(&kept, &banned, &left);
    printf("kept %d, banned %d, %d to go; saved in %s. ./factreview carries on,\n"
           "./factreview -a applies them.\n", kept, banned, left, CHOICES);
  }
  return 0;
}

int main(int argc, char **argv)
{
  int at = 1;
  if (argc > 2) goto usage;
  if (argc == 2 && !strcmp(argv[1], "-k")) return check();
  if (loadfacts()) return 1;
  loadchoices();
  if (argc == 2 && !strcmp(argv[1], "-n")) return apply(1);
  if (argc == 2 && !strcmp(argv[1], "-a")) return apply(0);
  if (argc == 2) {
    char *end;
    long v = strtol(argv[1], &end, 10);
    if (*end || v < 1 || v > nfact) goto usage;
    at = v;
  } else {
    /* carry on at the first fact not chosen yet */
    while (at <= nfact && choice[at]) at++;
  }
  return review(at);
usage:
  fprintf(stderr, "usage: factreview [-n | -a | -k | N]\n");
  return 2;
}
