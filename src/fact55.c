/* fact55.c - fact 55 of doc/facts.txt, as text.
 *
 *   1^3/2 + 2^3/4 + 3^3/8 + 4^3/16 + ... = 26: the cubes over the powers
 *   of 2 add up to exactly 26, twice the 13 ways three runners can
 *   finish a race when ties are allowed.
 *
 * Sum n^3 x^n = x (1 + 4x + x^2) / (1 - x)^4, which at x = 1/2 is
 * (1/2)(13/4)/(1/16) = 26. In general sum n^k / 2^n is twice the kth
 * ordered Bell (Fubini) number, the count of ways to rank k things with
 * ties: 2, 6, 26, 150, 1082 for k = 1 to 5. For three runners A, B, C
 * there are 6 orders with no tie, 6 with two tied and 1 with all three
 * tied: 13.
 *
 *   ./fact55        show it: the terms and running sums, and the 13
 *                   finishes
 *   ./fact55 N      sum n^N / 2^n, worked out and as twice a Fubini
 *                   number (N from 1 to 18)
 *   ./fact55 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long long u64;

/* the ordered Bell numbers, a(k) = sum over j of C(k, j) a(k - j), a(0) = 1 */
static u64 fubini(int k)
{
  u64 a[20], c[20][20];
  int i, j;
  for (i = 0; i < 20; i++)
    for (j = 0; j <= i; j++) c[i][j] = j == 0 || j == i ? 1 : c[i - 1][j - 1] + c[i - 1][j];
  a[0] = 1;
  for (i = 1; i <= k; i++)
    for (a[i] = 0, j = 1; j <= i; j++) a[i] += c[i][j] * a[i - j];
  return a[k];
}

static long double sum(int k, int terms)
{
  long double s = 0, p;
  int n, i;
  for (n = 1; n <= terms; n++) {
    for (p = 1, i = 0; i < k; i++) p *= n;
    for (i = 0; i < n; i++) p /= 2;
    s += p;
  }
  return s;
}

/* the finishes of three runners with ties: each runner's place */
static int finishes(int out[][3])
{
  int a, b, c, k = 0;
  for (a = 0; a < 3; a++)
    for (b = 0; b < 3; b++)
      for (c = 0; c < 3; c++) {
        int used[3] = { 0 }, top;
        used[a] = used[b] = used[c] = 1;
        /* places must be 0, 1, ... with no gap */
        for (top = 0; top < 3 && used[top]; top++) ;
        if ((top < 3 && (used[2] || (top < 2 && used[1]))) || !used[0]) continue;
        out[k][0] = a; out[k][1] = b; out[k][2] = c; k++;
      }
  return k;
}

static int check(void)
{
  int f[27][3];
  long double s = sum(3, 200);
  return !(fubini(3) == 13 && finishes(f) == 13 && s > 25.999999L && s < 26.000001L &&
           13 * 16 / 8 == 26 && 2 * fubini(1) == 2 && 2 * fubini(4) == 150);
}

int main(int argc, char **argv)
{
  int k = 3, n, f[27][3], m, i;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    char *end;
    k = strtol(argv[1], &end, 10);
    if (*end || end == argv[1] || k < 1 || k > 18) {
      fprintf(stderr, "usage: fact55 [-c] [N]   (N from 1 to 18)\n");
      return 2;
    }
    printf("sum n^%d / 2^n = %.6Lf (summed to n = 400) = 2 x %llu = %llu\n", k, sum(k, 400), fubini(k),
           2 * fubini(k));
    return 0;
  }
  printf("fact 55: 1^3/2 + 2^3/4 + 3^3/8 + ... = 26, twice the 13 ways three runners\n"
         "can finish with ties allowed\n\n    n   n^3 / 2^n      running sum\n");
  for (n = 1; n <= 40; n++)
    printf("  %3d  %11.6Lf  %15.9Lf\n", n, sum(3, n) - sum(3, n - 1), sum(3, n));
  printf("\nx (1 + 4x + x^2) / (1 - x)^4 at x = 1/2: (1/2)(1 + 2 + 1/4) / (1/16) = 26\n\n");
  m = finishes(f);
  printf("the %d finishes of A, B and C (places from 1):\n\n", m);
  for (i = 0; i < m; i++) printf("  A %d  B %d  C %d\n", f[i][0] + 1, f[i][1] + 1, f[i][2] + 1);
  printf("\nsum n^k / 2^n for k = 1 to 8:");
  for (k = 1; k <= 8; k++) printf(" %llu", 2 * fubini(k));
  printf("\n");
  return 0;
}
