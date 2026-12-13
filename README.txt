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

Facts about 26
--------------

doc/facts.txt lists facts about 26. Each fact N comes with a program that
shows it as text (src/factNN.c) and one that shows it in an X window
through xcb (src/factNNx.c):

    make facts                build them all (needs only libxcb)
    ./fact01                  26 is in the middle of the first prime gap
    ./fact01x                 of size 5 between primes 9 and 10
    ./fact02                  26 is the sum of the first four odd primes
    ./fact02x
    ./fact03                  26 is the 10th semiprime
    ./fact03x
    ./fact01 -c               check a fact: exit 0 if it holds

fact01 N and fact01x N show the first prime gap of size N instead, and
fact02 N and fact02x N the sum of the first N odd primes, and fact03 N
and fact03x N the Nth semiprime. In the windows, left and right step
through N and escape quits.
