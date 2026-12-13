/* fact27.c - fact 27 of doc/facts.txt, as text.
 *
 *   Each human foot has 26 bones, and so has the adult spine.
 *
 * The foot: 7 tarsals (calcaneus, talus, navicular, cuboid and three
 * cuneiforms), 5 metatarsals and 14 phalanges (the big toe has 2, each
 * other toe 3). The spine: 24 vertebrae (7 cervical, 12 thoracic and
 * 5 lumbar) and below them the sacrum and the coccyx, each one bone
 * grown from several vertebrae fused together.
 * Sources: LibreTexts Medicine, "Tarsals, Metatarsals and Phalanges
 * (The Foot)"; https://en.wikipedia.org/wiki/Human_bones
 *
 *   ./fact27        show it: both tallies, bone by bone
 *   ./fact27 -c     check the fact, print nothing; exit 0 if it holds
 */
#include <stdio.h>
#include <string.h>

static const char *tarsals[] = { "calcaneus (heel bone)", "talus", "navicular", "cuboid",
                                 "medial cuneiform", "intermediate cuneiform",
                                 "lateral cuneiform" };
#define NT (int)(sizeof tarsals / sizeof *tarsals)
static const int toe[5] = { 2, 3, 3, 3, 3 };    /* phalanges in each toe, big toe first */
static const struct { const char *name; int count; } spine[] = {
  { "cervical vertebrae (neck)", 7 }, { "thoracic vertebrae (chest)", 12 },
  { "lumbar vertebrae (lower back)", 5 }, { "sacrum (5 vertebrae fused)", 1 },
  { "coccyx (3 to 5 vertebrae fused)", 1 },
};
#define NS (int)(sizeof spine / sizeof *spine)

static int phalanges(void) { int i, s = 0; for (i = 0; i < 5; i++) s += toe[i]; return s; }

static int check(void)
{
  int i, s = 0, rows;
  /* count the phalanges a second way, by rows: proximal, intermediate, distal */
  for (rows = 0, i = 0; i < 5; i++) rows += 1 + (toe[i] == 3) + 1;
  for (i = 0; i < NS; i++) s += spine[i].count;
  return !(NT == 7 && phalanges() == 14 && rows == 5 + 4 + 5 && NT + 5 + phalanges() == 26 &&
           spine[0].count + spine[1].count + spine[2].count == 24 && s == 26);
}

int main(int argc, char **argv)
{
  int i, k, num = 0, sum = 0;

  if (argc > 1 && !strcmp(argv[1], "-c")) return check();
  if (argc > 1) {
    fputs("usage: fact27 [-c]\n", stderr);
    return 2;
  }

  printf("fact 27: each human foot has 26 bones, and so has the adult spine\n\n"
         "(sources: LibreTexts Medicine, \"Tarsals, Metatarsals and Phalanges\n"
         "(The Foot)\"; https://en.wikipedia.org/wiki/Human_bones)\n");

  printf("\nthe foot\n\n  %d tarsals\n", NT);
  for (i = 0; i < NT; i++) printf("    %2d  %s\n", ++num, tarsals[i]);
  printf("  5 metatarsals\n");
  for (i = 0; i < 5; i++) printf("    %2d  metatarsal %d\n", ++num, i + 1);
  printf("  %d phalanges\n", phalanges());
  for (i = 0; i < 5; i++) {
    static const char *part[] = { "proximal", "intermediate", "distal" };
    for (k = 0; k < toe[i]; k++)
      printf("    %2d  toe %d, %s phalanx%s\n", ++num, i + 1, toe[i] == 2 && k == 1 ? "distal" : part[k],
             i == 0 && k == 0 ? " (big toe)" : "");
  }
  printf("\n  %d + 5 + %d = %d bones\n", NT, phalanges(), NT + 5 + phalanges());

  printf("\nthe adult spine\n\n");
  for (i = 0, num = 0; i < NS; i++) {
    printf("  %2d", spine[i].count);
    if (spine[i].count > 1) printf("  %-32s numbers %2d to %2d\n", spine[i].name, num + 1,
                                   num + spine[i].count);
    else printf("  %-32s number %d\n", spine[i].name, num + 1);
    num += spine[i].count;
    sum += spine[i].count;
  }
  printf("\n  %d + %d + %d = %d vertebrae, and the sacrum and coccyx: %d bones\n",
         spine[0].count, spine[1].count, spine[2].count,
         spine[0].count + spine[1].count + spine[2].count, sum);
  return 0;
}
