                          abcdefghijklmnopqrstuvwxyz

There is 26 letters in the alphabet, I checked with isalpha() and the keyboard.

The smallest grid size that can represent by direct depiction the essential
features of the lower case alphabet in natural orientation is 5x5 (25px).

Moving in three dimensions is forward or backward and/or left or right and/or
up or down by taking a single step gives 26 directions.

The 5x5 letters live in src/letters.h. Text is written in Ryan's 8x12
pixel font, the one nsachat uses (src/gui_font.h is nsachat's
c/gui_font.h, unchanged, and src/font.h reads it); the windows draw it
at 2x, each pixel a 2x2 square. Build and regenerate everything with:

    make            (needs a C compiler and zlib)

This writes png/5x5/<letter>.png (native 5x5), png/scaled/<letter>.png (20x),
png/infographic.png and doc/letters5x5.txt.

The telephone
-------------

telephone passes a string through every table and back, like the kids'
game of telephone with very good equipment:

    keyboard scancodes (PS/2 set 1) -> ascii -> words made only of the 26
    lowercase letters -> morse (heard through PipeWire) -> nato -> drawing
    instructions for each letter -> 5x5 pixels -> words -> text

Each stage is made only from the one before it, so the text at the end
shows that nothing was lost. It needs only libpipewire-0.3 and libxcb:

    make telephone
    ./telephone "Hello, World 42!"      window + morse audio
    ./telephone -t -s "Hello"           stages as text, no sound
    ./telephone -t -o sos.wav sos       also write the morse to a WAV
    ./telephone                         empty window, type into it
    make check                          verify the tables

The tables it uses are generated from doc/ by tools/mktable.awk:

    doc/ascii_words.txt   every printable ascii character as lowercase
                          words, with its US-layout set 1 scancode
                          (+ means shift). Upper case is "capital" then the
                          letter; each character becomes one word.
    doc/alpha_strokes.txt pen strokes that draw each 5x5 letter: points are
                          "xy" (column, row), "-" joins them into a line and
                          a space lifts the pen. In the drawing stage they
                          are spelled out, e.g. "down one zero line three
                          zero up".
    doc/alpha_morse.txt, doc/alpha_ps2_set1.txt (and alpha.txt for nato)

The primes
----------

primes lists every prime from 3, the first odd prime, up to 2^26,
4205260800 or 2^32 (inclusive), one per line:

    make primes
    ./primes                  up to 2^26 (also: ./primes 26, ./primes 2^26)
    ./primes 4205260800       up to 4205260800
    ./primes 32               up to 2^32 (also: ./primes 2^32)
    ./primes -c 32            only the count

It is a segmented sieve over the odd numbers, so it needs under 1 MB of
memory and a few seconds even at 2^32. The counts are

    2^26          3957808 primes, the largest 67108859
    4205260800  199234206 primes, the largest 4205260799
    2^32        203280220 primes, the largest 4294967291

and the full list up to 2^32 is about 2.2 GB of text.

The last three
--------------

last3 tests the last three of the 2600 known minimal primes in base 21,
the only ones too long to have been proven prime here:

    A^1631 6FK        1634 digits (A 1631 times, then 6FK)
    4 0^47333 9G      47336 digits
    C F^479147 0K     479150 digits

    make last3
    ./last3                   all three, the shortest first
    ./last3 2                 only the second
    ./last3 'G 0^500 FK'      most base 21 numbers with one run
    ./last3 -a 7 1            to base 7 instead of 5
    ./last3 -c                check it on numbers with known answers

It is the strong probable prime test (Miller-Rabin), so "composite" is
certain and "probable prime" is all but certain, not a proof. All three
are probable primes. It needs no
libraries, only a C compiler with OpenMP. On 4 cores the three take 0.1
seconds, 20 seconds and roughly half an hour.

A long run saves its place every minute, so after ctrl-c the same command
goes on from where it was.

Digits
------

digits writes the first digits of pi, phi (the golden ratio) or the
square root of 26, without the decimal point:

    make digits
    ./digits                  31415926535897932384626433832795
    ./digits -n 1000          how many digits, 32 unless given, up to 2^32
    ./digits -f phi           pi (the default), phi or sqrt26
    ./digits -h               show the options

The digits before the point count, so -n 5 gives 31415, and the last
digit is cut off, not rounded. It needs no libraries, only a C compiler
with OpenMP, and is quick on processors with fused multiply-add (most
since 2013). On 4 cores and 16 GB of memory:

    digits           pi            phi, sqrt26
    10,000,000       2 seconds     under a second
    100,000,000      25 seconds    about a second
    2^32             50 minutes    about a minute

2^32 digits of pi used 13.6 GB. With less memory, long products are cut
in pieces, which takes longer.

Finding 26
----------

find26 reads base 10 digits from stdin and looks for 26, any other
multiple of 26 of up to 5 digits, digits that spell their own index, and
the first time things happen:

    make find26
    ./digits -n 1000 | ./find26       every find, then a summary
    ./digits -n 1000 | ./find26 -m    without the multiples 52 to 99996
    ./digits -n 1000 | ./find26 -q    only the summary
    ./find26 -c                       check it against a slow search

The first digit is at index 1. Each line begins with the index where the
find starts and the one where it ends. In pi:

    7-8: 26 (no. 1), 78/26 = 3 as the stream begins
    22-23: 26 (no. 2) | 15 since the last 26, gap 13, digital sum 72
    25-26: 33 = the first double digit, ends at 26, 26 is also the first
           2 digits to repeat
    33: 0 = the first 0, the last of the ten digits to come, 33 is also
        the first double digit
    49-50: 51 = the index right after it
    359-361: 360 = the index it crosses with digit 2 of 3

(the long lines are not really broken).

    26          each one after the first tells how many digits were read
                since the last one, how many are in the gap between them
                and the digital sum of the gap
    joined      the start and end written as one number, when that is a
                multiple of the digits found there: 7-8 is 78 = 3 x 26
    indexes     digits that spell an index they are at, whether they start
                at it, end at it or cross it, or the index right after them
    firsts      the first of each digit, the first double digit and each
                longer run, the first 2 to 5 digits to come a second time,
                and when the index of one is the value of another

Lengths, sums and indexes that are multiples of 26 are marked, and so is
each longest gap yet. The summary sets the counts next to what random
digits would give. Multiples may overlap, and zeros in front do not count.

In the first 100,000,000 digits of pi the 26 at 7-8 is the only find whose
joined quotient is also what pi begins with.

Anything but a digit is an error (exit status 1), so 3.14 stops at the
point. Only one newline at the very end is let through, as digits writes
one.

Proper words
------------

ASCII has three types of graphical character: 26 letters (isalpha, in
either case), 10 digits (isdigit) and 32 dodads, also called punctuation
(ispunct). proper cuts text into runs of one type:

    proper word              2 to 25 letters, terminated by any nonletter
    single letter            1 letter alone
    abominable letteration   26 or more letters
    proper number            a sequence of digits
    proper marking           a sequence of punctuation
    proper spacing           a sequence of spaces and newlines

    make proper
    ./proper file.txt         count each type (or read stdin)
    ./proper -w file.txt      only the proper words, one per line
    ./proper -nm -f file.txt  only numbers and markings, as the input was
                              laid out, everything else turned to spaces

The selections are -w words, -n numbers, -m markings, -l single letters
and -a abominable letterations. Any other byte (tab, carriage return,
bytes above 127) separates runs and is turned to a space by -f.

src/isword.c has isword(char *str, size_t len): 0 for not a word, 1 for
a single letter, or the length 2-25 of the proper word at str.

Facts about 26
--------------

doc/facts.txt lists 61 facts about 26. Each fact N comes with a program
that shows it as text (src/factNN.c) and one that shows it in an X window
through xcb (src/factNNx.c):

    make facts                build them all (needs only libxcb and libm)
    make check-facts          check every fact (needs no X)
    ./fact01 -c               check one fact: exit 0 if it holds

    ./fact01  ./fact01x       26 is in the middle of the first prime gap
                              of size 5 between primes 9 and 10
    ./fact02  ./fact02x       26 is the sum of the first four odd primes
    ./fact03  ./fact03x       26 is the 10th semiprime
    ./fact04  ./fact04x       26 is between a square and a cube
    ./fact05  ./fact05x       26 is deficient, sigma 42, phi 12
    ./fact06  ./fact06x       26 = 5 + 6 + 7 + 8, its only run
    ./fact07  ./fact07x       26 = 1^2 + 5^2 = 1^2 + 3^2 + 4^2
    ./fact08  ./fact08x       26 is a nontotient and a noncototient
    ./fact09  ./fact09x       26 is not a palindrome, 26^2 = 676 is
    ./fact10  ./fact10x       26 in other bases: 11010, 222, 1A
    ./fact11  ./fact11x       26! orderings of the alphabet; 2^26 = 64 MiB
    ./fact12  ./fact12x       1^2 + ... + 24^2 = 70^2: 26-dim rho
    ./fact13  ./fact13x       26 ways to pair up 5 people by phone
    ./fact14  ./fact14x       5 plane cuts make 26 pieces of a cube
    ./fact15  ./fact15x       a cube has 26 neighbours in a 3D grid
    ./fact16  ./fact16x       a cube has 26 corners, edges and faces
    ./fact17  ./fact17x       two Archimedean solids have 26 faces
    ./fact18  ./fact18x       there are 26 sporadic simple groups
    ./fact19  ./fact19x       bosonic strings need 26 dimensions
    ./fact20  ./fact20x       F4 has dimension 52 and a 26-dim rep
    ./fact21  ./fact21x       iron is element 26
    ./fact22  ./fact22x       iron-56, 26 protons, least mass per nucleon
    ./fact23  ./fact23x       aluminium-26 decays to magnesium-26
    ./fact24  ./fact24x       Earth's axis precesses in about 26,000 years
    ./fact25  ./fact25x       a 26-second pulse in seismograms
    ./fact26  ./fact26x       Baez's 26 dimensionless constants
    ./fact27  ./fact27x       26 bones in a foot, 26 in the spine
    ./fact28  ./fact28x       time zones span 26 hours, UTC-12 to UTC+14
    ./fact29  ./fact29x       column labels: bijective base 26
    ./fact30  ./fact30x       26 = 3^3 - 1^3
    ./fact31  ./fact31x       the magic hexagram's lines all add to 26
    ./fact32  ./fact32x       10^2 + 24^2 = 26^2
    ./fact33  ./fact33x       26 is the 11th Ulam number
    ./fact34  ./fact34x       1/26 repeats 384615
    ./fact35  ./fact35x       26 reaches 1 in 10 Collatz steps
    ./fact36  ./fact36x       2^26 - 1 = 3 x 2731 x 8191
    ./fact37  ./fact37x       the 26th prime is 101
    ./fact38  ./fact38x       no compass and straightedge 26-gon
    ./fact39  ./fact39x       two groups of order 26: Z26 and D13
    ./fact40  ./fact40x       heterotic strings: 26 = 10 + 16
    ./fact41  ./fact41x       magnesium-26 and the age of the first rocks
    ./fact42  ./fact42x       iron's 6.4 keV line and black hole spin
    ./fact43  ./fact43x       the Sun is 26,700 light-years from Sgr A*
    ./fact44  ./fact44x       Mars launch windows every 26 months
    ./fact45  ./fact45x       26, k zeros, 3 is prime for k = 0 2 3 5 14 26 ...
    ./fact46  ./fact46x       45 degree steps reach 26 directions in 3D
    ./fact47  ./fact47x       2 x 13 and 2 x 31 use 1, 2, 3 once each
    ./fact48  ./fact48x       26 = 222 in base 3
    ./fact49  ./fact49x       there are 26 minimal primes
    ./fact50  ./fact50x       no twin primes between 26^2 and 28^2
    ./fact51  ./fact51x       the 10th semiprime 26 is below the 10th prime
    ./fact52  ./fact52x       the divisors of 26 multiply to 676
    ./fact53  ./fact53x       n x reverse(n) + 1 is prime for 24, 25, 26
    ./fact54  ./fact54x       26 of the first 100 primes end in 3
    ./fact55  ./fact55x       sum n^3 / 2^n = 26
    ./fact56  ./fact56x       26 is the first pair of digits to repeat in pi
    ./fact57  ./fact57x       pi's first doubled digit, 33, ends at position 26
    ./fact58  ./fact58x       pi's first 0 is at position 33
    ./fact59  ./fact59x       26 is the last number to need six hexagonal numbers
    ./fact60  ./fact60x       one of 13 that four hexagonal numbers cannot make
    ./fact61  ./fact61x       the first two 26s in pi are at 7 and 22: 22/7

fact01 N and fact01x N show the first prime gap of size N instead, and
fact02 N and fact02x N the sum of the first N odd primes, and fact03 N
and fact03x N the Nth semiprime. Facts 4 to 61 that take a number:

    fact04 N   search up to N instead of 10^7 (to 10^18)
    fact05 N   the divisors, sigma, aliquot sum, kind and phi of N
    fact06 N   every sum of consecutive numbers that makes N
    fact07 N   every sum of two and of three squares that makes N
    fact08 N   whether N is a nontotient and a noncototient, with any n
    fact09 N   list such numbers up to N instead of 10^5
    fact10 N   N in every base from 2 to 36
    fact11 N   shows N! and 2^N for N from 1 to 1000
    fact12 N   searches pyramid sums up to N for squares
    fact13 N   lists the ways for N people (1 to 14)
    fact14 N   the table of cake numbers up to N cuts
    fact15 N   the neighbours in N dimensions (1 to 12)
    fact16 N   the faces of the N-cube and PG(N-1,3) (1 to 10)
    fact19 N   the same numbers for D dimensions (2 to 1000)
    fact21 N   the configuration, period and group of element Z (1 to 118)
    fact22 N   the mass formula's terms for mass number A (2 to 300)
    fact23 N   what is left of aluminium-26 after N years
    fact24 N   where the pole is N years from now
    fact25 N   the synthetic test with a period of N seconds
    fact28 N   shows the clock and date at each offset at N:00 UTC (0 to 23)
    fact29 N   gives the label of column N, or the number of a label like AA
    fact30 N   every way to write N as a difference of two cubes (to 10^12)
    fact31 N   the Nth of the 80 different star arrangements
    fact32 N   every right triangle with whole sides and hypotenuse N
    fact33 N   the first N Ulam numbers (to 10000)
    fact34 N   the long division of 1/N (2 to 10^6)
    fact35 N   the Collatz path from N (to 10^15)
    fact36 N   factors 2^N - 1 (1 to 64)
    fact37 N   the Nth prime (to 10^7)
    fact38 N   whether the regular N-gon can be drawn (3 to 10^9)
    fact39 N   the two groups of order 2N for an odd prime N
    fact41 N   the isochron of a rock formed N thousand years after the first
    fact42 N   adds spin N/1000 to the table
    fact43 N   N parsecs in light-years
    fact44 N   the launch windows up to the year N
    fact45 N   26, k zeros, 3 for k from 0 to N (to 300)
    fact46 N   the directions for steps of N degrees (N divides 90)
    fact47 N   the prime factors of N and their digits (2 to 10^12)
    fact48 N   every number of three equal prime digits up to N (to 10^7)
    fact49 N   how many primes up to N hold each minimal prime (to 10^8)
    fact50 N   the n up to N with the fewest twins (to 10^4)
    fact51 N   the Nth prime and semiprime (to 10^6)
    fact52 N   every such number up to N (to 10^5)
    fact53 N   the runs of three up to N (to 10^6, about a minute)
    fact54 N   the last digits of the first N primes (to 10^7)
    fact55 N   sum n^N / 2^n as twice a Fubini number (1 to 18)
    fact56 N   the first string of N digits to repeat in pi (1 to 5)
    fact57 N   the first run of N equal digits in pi (2 to 6)
    fact58 N   the last string of N digits to appear in pi (1 to 3)
    fact59 N   the shortest sums of hexagonal numbers for N (to 10^6)
    fact60 N   the numbers up to N that need more than four (to 10^6)
    fact61 N   the pair of digits whose ratio is Nth closest to pi (1 to 100)

The window programs fact30x to fact61x take the same N where it fits
(fact41x, fact42x and fact43x as above, fact44x the Nth window, fact45x
the k to write out, fact46x the step, fact48x the Nth such number,
fact49x the first prime from N made of 0 1 4 6 8 9, fact54x 10 x N
primes, fact55x the power, fact58x 1 or 2 only, fact59x up to 200, fact60x the
Nth of the 13); fact40x takes none.

The windows open at 1920 x 1080. In them, left and right step through N
where there is one, the help line under the title names any other keys,
and escape or q quits.
doc/facts-candidates.txt keeps the facts that have no program yet.

Keeping or banning facts
------------------------

factreview (src/factreview.c) goes through doc/facts.txt in the
terminal, one fact a screen, and asks about each:

    make factreview
    ./factreview              start, or carry on where you stopped
    ./factreview N            start at fact N

    k                         keep it
    u                         ban it as unremarkable
    c                         ban it as a coincidence
    w                         open its window (./factNNx) to look at
    t                         page its text program's output (./factNN)
    left, right               step back or on without choosing
    q                         quit; the choices so far are kept

Each choice is saved in doc/facts-review.txt straight away. After the
last fact it lists what it will ban and how the rest are numbered
again, and a applies that (or ./factreview -n to see it and -a to apply
it later). Applying adds the banned facts, word for word with the date,
the reason and their old number, to doc/facts-banned.txt; takes them
out of doc/facts.txt; deletes their src/factNN.c and src/factNNx.c;
numbers the rest 1, 2, 3, ... in the same order, renaming their files
and rewriting the numbers in the Makefile, README.txt, doc/ and src/;
and deletes the built programs whose number changed. It then lists any
line that still names a banned fact (a cross-reference to one in
another fact's text, say) to fix by hand, and any header only banned facts used. It does
not touch git: look at git diff, make check-facts, then commit.

Banned facts never come back: ./factreview -k, which make check-facts
runs, fails if the first paragraph of a banned fact is in
doc/facts.txt or doc/facts-candidates.txt again.

The letter cube
---------------

doc/letter-cube-spec.pdf puts the 26 letters on the 6 faces, 8 corners
and 12 edges of a cube, on the 26 small cubes of a 3x3x3 block without
its middle, and on the 26 faces of a rhombicuboctahedron, by one rule.
png/letter-cube-spec/page-1.png to page-7.png are its pages, 1669 x 2160.

The movie
---------

reel (src/reel.c) runs each window program, films it, presses right a
couple of times to show more examples, and joins the pictures into one
movie with ffmpeg: an opening card, every fact sliding in after the
last, its examples fading one into the next, and a closing card, with a
thin bar along the bottom for how far along it is.

    make movie                build the facts and reel and make
                              twentysix.mp4 in 4K (3840 x 2160)
    sh tools/movie.sh -s 1    the same at 1920 x 1080, much faster
    ./reel 26 47 49           only those facts (needs an X display)

tools/movie.sh starts a hidden X server (Xvfb) when there is no
DISPLAY. reel's options: -o file (- for raw rgb24 on stdout), -s scale
1 to 4 (3 is 4K), -n examples per fact (2), -t pace (2 is half speed),
-r frames per second (30), -p dir to keep each picture as a .ppm. It
needs ffmpeg, and Xvfb for tools/movie.sh.
