CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
LDLIBS = -lz

TEL_CFLAGS := $(shell pkg-config --cflags libpipewire-0.3 xcb)
TEL_LIBS   := $(shell pkg-config --libs libpipewire-0.3 xcb) -lm

TABLES = doc/alpha_morse.txt doc/alpha_ps2_set1.txt doc/alpha_strokes.txt \
         doc/ascii_words.txt

TEL_SRC = src/telephone.c src/pipeline.c src/audio.c src/window.c
TEL_HDR = src/pipeline.h src/audio.h src/window.h src/letters.h src/table.h

all: twentysix telephone primes proper primegen26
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

# primegen26 needs GMP; primegen26x (the X window) also needs libxcb and
# is not part of all
PG26_SRC = src/primegen26.c src/primegen26.h
XCB_CFLAGS := $(shell pkg-config --cflags xcb 2>/dev/null)
XCB_LIBS   := $(shell pkg-config --libs xcb 2>/dev/null || echo -lxcb)

primegen26: src/pg26.c $(PG26_SRC)
	$(CC) $(CFLAGS) -o $@ src/pg26.c src/primegen26.c -lgmp -lm

primegen26x: src/pg26x.c $(PG26_SRC)
	$(CC) $(CFLAGS) $(XCB_CFLAGS) -o $@ src/pg26x.c src/primegen26.c \
	  -lgmp $(XCB_LIBS) -lm

check: telephone proper primegen26
	./telephone -c
	./proper -c
	./primegen26 -t

clean:
	rm -f twentysix telephone primes proper primegen26 primegen26x src/table.h

.PHONY: all check clean
