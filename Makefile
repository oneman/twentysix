CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
LDLIBS = -lz

TEL_CFLAGS := $(shell pkg-config --cflags libpipewire-0.3 xcb)
TEL_LIBS   := $(shell pkg-config --libs libpipewire-0.3 xcb) -lm

TABLES = doc/alpha_morse.txt doc/alpha_ps2_set1.txt doc/alpha_strokes.txt \
         doc/ascii_words.txt

TEL_SRC = src/telephone.c src/pipeline.c src/audio.c src/window.c
TEL_HDR = src/pipeline.h src/audio.h src/window.h src/letters.h src/table.h

# facts 4 to 61 are each one source file (plus src/factwin.c for the windows)
NEWFACTS  = fact04 fact05 fact06 fact07 fact08 fact09 fact10 fact11 fact12 \
            fact13 fact14 fact15 fact16 fact17 fact18 fact19 fact20 fact21 \
            fact22 fact23 fact24 fact25 fact26 fact27 fact28 fact29 \
            fact30 fact31 fact32 fact33 fact34 fact35 fact36 fact37 fact38 \
            fact39 fact40 fact41 fact42 fact43 fact44 fact45 fact46 \
            fact47 fact48 fact49 fact50 fact51 fact52 fact53 fact54 fact55 \
            fact56 fact57 fact58 fact59 fact60 fact61
NEWFACTSX = $(NEWFACTS:=x)
FACTS  = fact01 fact02 fact03 $(NEWFACTS)
FACTSX = fact01x fact02x fact03x $(NEWFACTSX)
XCB_CFLAGS := $(shell pkg-config --cflags xcb)
XCB_LIBS   := $(shell pkg-config --libs xcb)

all: twentysix telephone primes last3 digits find26 proper facts reel factreview
	./twentysix .

twentysix: src/twentysix.c src/png.c src/png.h src/font.h src/gui_font.h src/letters.h
	$(CC) $(CFLAGS) -o $@ src/twentysix.c src/png.c $(LDLIBS)

# the C program's tables are generated from the doc/ lookup files
src/table.h: tools/mktable.awk $(TABLES)
	awk -f tools/mktable.awk $(TABLES) > $@

telephone: $(TEL_SRC) $(TEL_HDR)
	$(CC) $(CFLAGS) -D_DEFAULT_SOURCE $(TEL_CFLAGS) -o $@ $(TEL_SRC) $(TEL_LIBS)

primes: src/primes.c
	$(CC) $(CFLAGS) -o $@ src/primes.c

# floating point FFTs on every core, built for the machine it is made on
LAST3_CFLAGS = -O3 -march=native -fopenmp -ffp-contract=fast \
               -fno-math-errno -fno-trapping-math

last3: src/last3.c
	$(CC) $(CFLAGS) $(LAST3_CFLAGS) -o $@ src/last3.c -lm

# exact arithmetic in floating point: products must not be fused on their own
DIGITS_CFLAGS = -O3 -march=native -fopenmp -ffp-contract=off \
                -fno-math-errno -fno-trapping-math

digits: src/digits.c
	$(CC) $(CFLAGS) $(DIGITS_CFLAGS) -o $@ src/digits.c -lm

find26: src/find26.c
	$(CC) $(CFLAGS) -o $@ src/find26.c

proper: src/proper.c src/isword.c src/isword.h
	$(CC) $(CFLAGS) -o $@ src/proper.c src/isword.c

# the facts about 26 in doc/facts.txt: factNN as text, factNNx in xcb
facts: $(FACTS) $(FACTSX)

fact01: src/fact01.c src/primegap.c src/primegap.h
	$(CC) $(CFLAGS) -o $@ src/fact01.c src/primegap.c

fact01x: src/fact01x.c src/primegap.c src/primegap.h src/factwin.c src/factwin.h src/font.h src/gui_font.h src/letters.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/fact01x.c src/primegap.c src/factwin.c $(XCB_LIBS)

fact02: src/fact02.c
	$(CC) $(CFLAGS) -o $@ src/fact02.c

fact02x: src/fact02x.c src/factwin.c src/factwin.h src/font.h src/gui_font.h src/letters.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/fact02x.c src/factwin.c $(XCB_LIBS)

fact03: src/fact03.c
	$(CC) $(CFLAGS) -o $@ src/fact03.c

fact03x: src/fact03x.c src/factwin.c src/factwin.h src/font.h src/gui_font.h src/letters.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/fact03x.c src/factwin.c $(XCB_LIBS)

$(NEWFACTS): %: src/%.c
	$(CC) $(CFLAGS) -o $@ $< -lm

$(NEWFACTSX): %: src/%.c src/factwin.c src/factwin.h src/font.h src/gui_font.h src/letters.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ $< src/factwin.c $(XCB_LIBS) -lm

# the headers some of facts 30 to 61 share
fact30x fact31x fact32x fact33x fact34x fact35x fact36x fact37x \
fact38x fact39x fact40x fact41x fact42x fact43x fact44x fact45x fact46x \
fact47x fact48x fact49x fact50x fact51x fact52x fact53x fact54x fact55x \
fact56x fact57x fact58x fact59x fact60x fact61x: src/factx.h src/font.h src/gui_font.h src/letters.h
fact31 fact31x: src/hexagram.h
fact45 fact45x: src/bigmr.h
fact56 fact57 fact58: src/pi.h
fact56x fact57x fact58x: src/pi.h src/pigrid.h
fact59 fact59x fact60 fact60x: src/hexnum.h
fact59x fact60x: src/hexfig.h
fact61 fact61x: src/pi.h src/piratio.h

# the movie: films every factNNx and writes twentysix.mp4 (needs ffmpeg);
# tools/movie.sh runs it on Xvfb when there is no display
reel: src/reel.c src/font.h src/gui_font.h src/letters.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/reel.c $(XCB_LIBS)

# go through the facts one by one, keep or ban each, number the rest again
factreview: src/factreview.c
	$(CC) $(CFLAGS) -o $@ src/factreview.c

movie: facts reel
	sh tools/movie.sh

check: telephone proper find26 check-facts
	./telephone -c
	./proper -c
	./find26 -c

# check every fact, and that no banned fact is back; needs no X, PipeWire or zlib
check-facts: $(FACTS) factreview
	for f in $(FACTS); do ./$$f -c || { echo "$$f: fact does not hold"; exit 1; }; done
	./factreview -k

clean:
	rm -f twentysix telephone primes last3 digits find26 proper reel factreview $(FACTS) $(FACTSX) src/table.h

.PHONY: all facts movie check check-facts clean
