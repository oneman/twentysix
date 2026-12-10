/* proper.c - count, or pick out, the proper words, numbers and markings.
 *
 *   ./proper [-wnmla] [-f] [-c] [file]
 *
 * ASCII has three types of graphical character: 26 letters (isalpha, in
 * either case), 10 digits (isdigit) and 32 dodads, also called punctuation
 * (ispunct). The input, a file or stdin when there is no file or it is
 * "-", is cut into runs of one type:
 *
 *   proper word              2 to 25 letters, terminated by any nonletter
 *   single letter            1 letter alone
 *   abominable letteration   26 or more letters
 *   proper number            a sequence of digits
 *   proper marking           a sequence of punctuation
 *   proper spacing           a sequence of spaces and newlines
 *
 * Any other byte (tab, carriage return, other control bytes, anything
 * above 127) is none of these and only separates the runs around it.
 *
 * With no option, print how many of each nonspacing type there are.
 *
 * With one or more of these options, print only the selected types:
 *
 *   -w  proper words              -n  proper numbers
 *   -m  proper markings           -l  single letters
 *   -a  abominable letterations
 *
 * one per line, or with -f as the input was formatted: every byte of an
 * unselected type is replaced by a space, spacing is kept as it was, and
 * the output is exactly as long as the input. -f alone selects every type.
 *
 * -c checks isword() against a list of cases.
 */
#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "isword.h"

enum { WORD, NUMBER, MARKING, LETTER, ABOMINATION, SPACING, OTHER, NTYPES };
enum { C_NONE, C_LETTER, C_DIGIT, C_PUNCT, C_SPACE, C_OTHER };

static const char *const name[] = {
  "proper words", "proper numbers", "proper markings", "single letters",
  "abominable letterations",
};

static unsigned long long count[NTYPES];
static int selected[NTYPES];
static int selecting, layout;

static int run = C_NONE;              /* class of the run being read */
static int abominable;                /* the letter run reached 26 */
static char pend[WORD_MAX + 1];       /* its letters until then */
static size_t npend;

static char out[1 << 16];
static size_t outlen;

static void flush(void)
{
  if (outlen && fwrite(out, 1, outlen, stdout) != outlen) {
    perror("proper: write");
    exit(1);
  }
  outlen = 0;
}

static void emit(int c)
{
  if (outlen == sizeof out)
    flush();
  out[outlen++] = (char)c;
}

static int classify(int c)
{
  if (isalpha(c))
    return C_LETTER;
  if (isdigit(c))
    return C_DIGIT;
  if (ispunct(c))
    return C_PUNCT;
  if (c == ' ' || c == '\n')
    return C_SPACE;
  return C_OTHER;
}

static int type_of(int class)
{
  switch (class) {
  case C_DIGIT: return NUMBER;
  case C_PUNCT: return MARKING;
  case C_SPACE: return SPACING;
  default:      return OTHER;
  }
}

/* one byte of a token whose type is known */
static void put(int type, int c)
{
  if (!selecting)
    return;
  if (selected[type])
    emit(c);
  else if (layout)
    emit(type == SPACING ? c : ' ');
}

static void put_pending(int type)
{
  size_t i;

  for (i = 0; i < npend; i++)
    put(type, (unsigned char)pend[i]);
  npend = 0;
}

static void end_token(int type)
{
  count[type]++;
  if (selecting && !layout && selected[type])
    emit('\n');
}

static void end_run(void)
{
  int n;

  switch (run) {
  case C_NONE:
    return;
  case C_LETTER:
    if (abominable) {
      end_token(ABOMINATION);
    } else {
      /* the run is over, so its letters are terminated: 1..25 of them */
      n = isword(pend, npend);
      put_pending(n == 1 ? LETTER : WORD);
      end_token(n == 1 ? LETTER : WORD);
    }
    break;
  default:
    end_token(type_of(run));
  }
  run = C_NONE;
  abominable = 0;
  npend = 0;
}

static void feed(int c)
{
  int class = classify(c);

  if (class != run) {
    end_run();
    run = class;
  }
  if (class != C_LETTER) {
    put(type_of(class), c);
  } else if (abominable) {
    put(ABOMINATION, c);
  } else {
    pend[npend++] = (char)c;
    if (npend == sizeof pend && isword(pend, npend) == 0) {
      abominable = 1;
      put_pending(ABOMINATION);
    }
  }
}

static int process(FILE *f, const char *path)
{
  unsigned char buf[1 << 16];
  size_t n, i;

  while ((n = fread(buf, 1, sizeof buf, f)) > 0)
    for (i = 0; i < n; i++)
      feed(buf[i]);
  if (ferror(f)) {
    perror(path);
    return 1;
  }
  end_run();
  return 0;
}

/* ------------------------------------------------------------------ */
/* self check                                                          */

static int check(void)
{
  static const struct { const char *s; size_t len; int want; } cases[] = {
    { "", 0, 0 },
    { "1", 1, 0 },
    { ".", 1, 0 },
    { " ", 1, 0 },
    { "a", 1, 1 },
    { "Z", 1, 1 },
    { "a.", 2, 1 },
    { "ab", 2, 2 },
    { "ab", 1, 1 },             /* len ends it after one letter */
    { "abc", 0, 0 },
    { "1ab", 3, 0 },
    { "ab1", 3, 2 },
    { "ab cd", 5, 2 },
    { "Hello, world", 12, 5 },
    { "don't", 5, 3 },
    { "x\tx", 3, 1 },
    { "\xe9t\xe9", 3, 0 },      /* bytes above 127 are not letters */
    { "abcdefghijklmnopqrstuvwxy", 25, 25 },
    { "abcdefghijklmnopqrstuvwxy.", 26, 25 },
    { "abcdefghijklmnopqrstuvwxyz", 26, 0 },
    { "abcdefghijklmnopqrstuvwxyz", 25, 25 },
    { "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz", 52, 0 },
    { "ABCDEFGHIJKLMNOPQRSTUVWXYZ", 26, 0 },
  };
  char buf[64];
  size_t i;
  int c, n, bad = 0, letters = 0, digits = 0, dodads = 0;

  for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
    memcpy(buf, cases[i].s, strlen(cases[i].s) + 1);
    n = isword(buf, cases[i].len);
    if (n != cases[i].want) {
      printf("isword(\"%s\", %zu) = %d, want %d\n",
             cases[i].s, cases[i].len, n, cases[i].want);
      bad++;
    }
  }
  if (isword(NULL, 0) != 0) {
    printf("isword(NULL, 0) != 0\n");
    bad++;
  }
  for (c = 0; c < 256; c++) {
    letters += isalpha(c) != 0;
    digits += isdigit(c) != 0;
    dodads += ispunct(c) != 0;
  }
  if (letters != 2 * 26 || digits != 10 || dodads != 32) {
    printf("%d letters (26 in two cases), %d digits, %d dodads\n",
           letters, digits, dodads);
    bad++;
  }
  printf("%zu isword cases, character types: %s\n",
         sizeof cases / sizeof cases[0] + 1, bad ? "FAIL" : "ok");
  return bad != 0;
}

static void usage(void)
{
  fprintf(stderr, "usage: proper [-wnmla] [-f] [-c] [file]\n");
  exit(2);
}

int main(int argc, char **argv)
{
  const char *path = "-";
  FILE *f = stdin;
  int opt, t, err;

  while ((opt = getopt(argc, argv, "wnmlafch")) != -1) {
    switch (opt) {
    case 'w': selected[WORD] = 1; break;
    case 'n': selected[NUMBER] = 1; break;
    case 'm': selected[MARKING] = 1; break;
    case 'l': selected[LETTER] = 1; break;
    case 'a': selected[ABOMINATION] = 1; break;
    case 'f': layout = 1; break;
    case 'c': return check();
    default: usage();
    }
  }
  if (argc - optind > 1)
    usage();
  if (optind < argc)
    path = argv[optind];

  for (t = WORD; t <= ABOMINATION; t++)
    selecting |= selected[t];
  if (layout && !selecting)
    for (t = WORD; t <= ABOMINATION; t++)
      selected[t] = 1;
  selecting |= layout;

  if (strcmp(path, "-") != 0 && (f = fopen(path, "rb")) == NULL) {
    perror(path);
    return 1;
  }
  err = process(f, path);
  if (f != stdin)
    fclose(f);

  if (!selecting)
    for (t = WORD; t <= ABOMINATION; t++)
      printf("%llu %s\n", count[t], name[t]);
  flush();
  if (fflush(stdout) != 0) {
    perror("proper: write");
    return 1;
  }
  return err;
}
