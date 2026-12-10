                          abcdefghijklmnopqrstuvwxyz

There is 26 letters in the alphabet, I checked with isalpha() and the keyboard.

The smallest grid size that can represent by direct depiction the essential
features of the lower case alphabet in natural orientation is 5x5 (25px).

Moving in three dimensions is forward or backward and/or left or right and/or
up or down by taking a single step gives 26 directions.

The 5x5 letters live in src/letters.h. Build and regenerate everything with:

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

The 26 variable prime polynomial
--------------------------------

Jones, Sato, Wada and Wiens (1976) wrote down a polynomial in the 26
letters a..z whose positive values, as the letters range over the
nonnegative integers, are exactly the primes:

    P = (k+2)(1 - B1^2 - B2^2 - ... - B14^2)

Each bracket B1..B14 is one equation of their Theorem 2.12; when all 14
are 0, P is the prime k+2, and otherwise P <= 0. Picking letters at
random never gives a prime: the proof is a recipe for the one point that
does. primegen26() in src/primegen26.c follows that recipe for any k:
Wilson's theorem gives g ((N-1)! + 1 = N(g+1) exactly when N = k+2 is
prime), a binomial trick gives h, j, p, q, w, z, and the rest are
solutions of Pell equations chosen as in the paper's proof.

    make primegen26           (needs GMP)
    ./primegen26              the primes 2..100, each made as a value of P
    ./primegen26 -v 2 151     a line for every N, composites included
    ./primegen26 -w 7         the 26 numbers and 14 brackets for N = 7
    ./primegen26 -r 100000    P at random points: never positive
    ./primegen26 -e a b ... z P at 26 numbers you choose
    ./primegen26 -t           self test

The catch is size. Already for the prime 2, a has 56 digits (the values
match Eric Zheng's explicit solution) and u has about 2^560 digits; for
the prime 3, a has about 2^3885 bits and u is about 2^2^2^3894. So
primegen26 computes each letter exactly only when it fits (-b, default
2^26 bits), and every letter modulo four random 62 bit primes M; a
tower of moduli gets a mod M without ever writing a or e down. Brackets
made only of exact letters are checked exactly, the rest modulo every M.
For a prime N, P = N; for a composite N only B2 (Wilson) fails and P =
N(1 - B2^2), computed exactly and always negative.

z = p^(K+1) must be exact, and it has about 2K^3 log2(4K) bits for
N = K+1, so the default limit stops at N = 154 (36 primes, up to 151, in 90
seconds). -b 28 reaches about N = 240.

primegen26x shows it all in an X window (needs libxcb too):

    make primegen26x
    ./primegen26x 7           left/right change N, n jumps to the next
                              prime, space sweeps N upwards, up/down
                              picks a letter and +/- changes it (and
                              the brackets it breaks turn red), r tries
                              random points, q quits

Each letter's size is drawn on a tower scale where one gridline is one
more 2^ in front.
