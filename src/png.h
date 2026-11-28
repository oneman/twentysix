/* png.h - tiny PNG writer (8-bit grayscale or RGB) on top of zlib. */
#ifndef PNG_H
#define PNG_H

/* channels: 1 = grayscale, 3 = RGB. pixels: w*h*channels bytes, row major.
 * Returns 0 on success, -1 on failure. */
int png_write(const char *path, int w, int h, int channels,
              const unsigned char *pixels);

#endif
