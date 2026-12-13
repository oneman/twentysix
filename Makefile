CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
LDLIBS = -lz

TEL_CFLAGS := $(shell pkg-config --cflags libpipewire-0.3 xcb)
TEL_LIBS   := $(shell pkg-config --libs libpipewire-0.3 xcb) -lm

TABLES = doc/alpha_morse.txt doc/alpha_ps2_set1.txt doc/alpha_strokes.txt \
         doc/ascii_words.txt

TEL_SRC = src/telephone.c src/pipeline.c src/audio.c src/window.c
TEL_HDR = src/pipeline.h src/audio.h src/window.h src/letters.h src/table.h

FACTS  = fact01 fact02 fact03
FACTSX = fact01x fact02x fact03x
XCB_CFLAGS := $(shell pkg-config --cflags xcb)
XCB_LIBS   := $(shell pkg-config --libs xcb)

all: twentysix telephone primes proper facts
	./twentysix .

twentysix: src/twentysix.c src/png.c src/png.h src/letters.h
	$(CC) $(CFLAGS) -o $@ src/twentysix.c src/png.c $(LDLIBS)

# the C program's tables are generated from the doc/ lookup files
src/table.h: tools/mktable.awk $(TABLES)
	awk -f tools/mktable.awk $(TABLES) > $@

telephone: $(TEL_SRC) $(TEL_HDR)
	$(CC) $(CFLAGS) -D_DEFAULT_SOURCE $(TEL_CFLAGS) -o $@ $(TEL_SRC) $(TEL_LIBS)

primes: src/primes.c
	$(CC) $(CFLAGS) -o $@ src/primes.c

proper: src/proper.c src/isword.c src/isword.h
	$(CC) $(CFLAGS) -o $@ src/proper.c src/isword.c

# the facts about 26 in doc/facts.txt: factNN as text, factNNx in xcb
facts: $(FACTS) $(FACTSX)

fact01: src/fact01.c src/primegap.c src/primegap.h
	$(CC) $(CFLAGS) -o $@ src/fact01.c src/primegap.c

fact01x: src/fact01x.c src/primegap.c src/primegap.h src/factwin.c src/factwin.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/fact01x.c src/primegap.c src/factwin.c $(XCB_LIBS)

fact02: src/fact02.c
	$(CC) $(CFLAGS) -o $@ src/fact02.c

fact02x: src/fact02x.c src/letters.h src/factwin.c src/factwin.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/fact02x.c src/factwin.c $(XCB_LIBS)

fact03: src/fact03.c
	$(CC) $(CFLAGS) -o $@ src/fact03.c

fact03x: src/fact03x.c src/factwin.c src/factwin.h
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/fact03x.c src/factwin.c $(XCB_LIBS)

check: telephone proper $(FACTS)
	./telephone -c
	./proper -c
	for f in $(FACTS); do ./$$f -c || { echo "$$f: fact does not hold"; exit 1; }; done

clean:
	rm -f twentysix telephone primes proper $(FACTS) $(FACTSX) src/table.h

.PHONY: all facts check clean
