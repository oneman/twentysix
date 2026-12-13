/* fact25.c - fact 25 of doc/facts.txt, as text.
 *
 *   Seismometers all over the world record a steady pulse with a period
 *   of 26 seconds.
 *
 * It has puzzled seismologists since the 1960s and comes from beneath
 * the sea in the Gulf of Guinea; gas forced through a volcanic conduit
 * is the likeliest explanation, but it is not yet confirmed. Source:
 * Universitaet Hamburg news, 11 July 2023, "26-second pulse"
 * (https://www.esrah.uni-hamburg.de/about/news/08-news-2023/
 * 2023-07-11-26-second-pulse-celine.html).
 *
 * The program does not use real seismograms. It works out the pulse's
 * frequency, then makes a SYNTHETIC test signal, a 26 s sine buried in
 * deterministic pseudo-random noise twice as strong, one sample a second
 * for 3000 s, and finds the period again with a discrete Fourier
 * transform, to show how the 26 s peak stands out of the noise.
 *
 *   ./fact25        show it: 1/26 Hz, then the synthetic test
 *   ./fact25 N      the same test with a period of N seconds (5 to 200)
 *   ./fact25 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NS 3000                    /* samples, 1 per second */
#define PI 3.14159265358979323846

static double sig[NS], amp[NS / 2 + 1];

/* the synthetic signal: a sine of the period plus noise (a sum of four
 * uniform numbers from a fixed LCG, so the same every run) */
static void make(double period)
{
  unsigned long long s = 2026;
  int i, k;
  for (i = 0; i < NS; i++) {
    double n = 0;
    for (k = 0; k < 4; k++) {
      s = s * 6364136223846793005ULL + 1442695040888963407ULL;
      n += (double)(s >> 11) / 9007199254740992.0 * 2 - 1;
    }
    sig[i] = sin(2 * PI * i / period) + 2 * n / sqrt(4 / 3.0);   /* noise std 2 */
  }
}

/* amplitude of each frequency k/NS Hz, by the plain DFT */
static void dft(void)
{
  int k, i;
  for (k = 0; k <= NS / 2; k++) {
    double re = 0, im = 0;
    for (i = 0; i < NS; i++) {
      double a = 2 * PI * (double)k * i / NS;
      re += sig[i] * cos(a);
      im -= sig[i] * sin(a);
    }
    amp[k] = 2 * sqrt(re * re + im * im) / NS;
  }
}

/* the strongest frequency above 1 mHz, refined between bins by a
 * parabola through the peak and its neighbours */
static double peak(int *bin)
{
  int k, best = 4;
  double a, b, c, d;
  for (k = 4; k < NS / 2; k++) if (amp[k] > amp[best]) best = k;
  a = amp[best - 1]; b = amp[best]; c = amp[best + 1];
  d = 0.5 * (a - c) / (a - 2 * b + c);
  *bin = best;
  return (best + d) / NS;
}

static int cmp(const void *a, const void *b)
{
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}

static double median(void)
{
  static double t[NS / 2 + 1];
  memcpy(t, amp, sizeof amp);
  qsort(t + 1, NS / 2, sizeof t[0], cmp);
  return t[1 + NS / 4];
}

/* the lag between 10 and 60 s where the signal best matches itself */
static int autolag(void)
{
  int lag, i, best = 10;
  double bv = -1e300;
  for (lag = 10; lag <= 60; lag++) {
    double v = 0;
    for (i = 0; i + lag < NS; i++) v += sig[i] * sig[i + lag];
    if (v > bv) { bv = v; best = lag; }
  }
  return best;
}

static int check(void)
{
  int bin, ok = 1;
  double f;
  ok &= fabs(1000.0 / 26 - 38.4615) < 1e-4 && fabs(86400.0 / 26 - 3323.0769) < 1e-4;
  make(26);
  dft();
  f = peak(&bin);
  ok &= fabs(1 / f - 26) < 0.5 && amp[bin] > 10 * median();
  ok &= autolag() == 26;                   /* a second, independent way */
  return !ok;
}

int main(int argc, char **argv)
{
  double period = 26, f;
  int bin, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    double v = strtod(argv[1], &end);
    if (*end || end == argv[1] || !(v >= 5 && v <= 200)) {
      fputs("usage: fact25 [-c] [N]   (N: the test period in seconds, 5 to 200)\n", stderr);
      return 2;
    }
    period = v;
  }

  if (period == 26) {
    printf("fact 25: seismometers all over the world record a steady pulse with a\n"
           "         period of 26 seconds\n\n");
    printf("  studied since the 1960s; it comes from beneath the sea in the Gulf of\n"
           "  Guinea; gas forced through a volcanic conduit is the likeliest cause,\n"
           "  not yet confirmed (source: Universitaet Hamburg news, 11 July 2023)\n\n");
  }
  printf("  period      %g s\n", period);
  printf("  frequency   1/%g Hz = %.4f mHz\n", period, 1000 / period);
  printf("  cycles      %.2f an hour, %.2f a day\n\n", 3600 / period, 86400 / period);

  printf("a SYNTHETIC test signal (not real data): a %g s sine of amplitude 1 in\n"
         "pseudo-random noise of standard deviation 2, sampled once a second for\n"
         "%d s. The first 60 samples:\n\n", period, NS);
  make(period);
  for (i = 0; i < 60; i++) printf("%6.2f%s", sig[i], i % 10 == 9 ? "\n" : " ");

  dft();
  f = peak(&bin);
  printf("\nits discrete Fourier transform, amplitude at k/%d Hz (strongest 8):\n\n", NS);
  {
    int order[8], n = 0, k, j;
    for (k = 4; k <= NS / 2; k++) {
      for (j = n; j > 0 && amp[order[j - 1]] < amp[k]; j--) if (j < 8) order[j] = order[j - 1];
      if (j < 8) { order[j] = k; if (n < 8) n++; }
    }
    printf("      k     mHz   period s   amplitude\n");
    for (j = 0; j < n; j++)
      printf("  %5d %7.3f %10.2f %11.4f%s\n", order[j], 1000.0 * order[j] / NS,
             (double)NS / order[j], amp[order[j]], j ? "" : "   <- the peak");
  }
  printf("\n  median amplitude %.4f: the peak stands %.0f times higher\n", median(),
         amp[bin] / median());
  printf("  between the bins the peak is at %.4f mHz: a period of %.2f s\n", 1000 * f, 1 / f);
  printf("  (the lag where the signal best matches itself, 10 to 60 s: %d s)\n", autolag());
  return 0;
}
