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
