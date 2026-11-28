CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99
LDLIBS = -lz

all: twentysix
	./twentysix .

twentysix: src/twentysix.c src/png.c src/png.h src/letters.h
	$(CC) $(CFLAGS) -o $@ src/twentysix.c src/png.c $(LDLIBS)

clean:
	rm -f twentysix

.PHONY: all clean
