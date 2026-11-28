/* png.c - tiny PNG writer: IHDR + one IDAT (zlib) + IEND. */
#include "png.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static void put32(unsigned char *p, unsigned long v)
{
  p[0] = (v >> 24) & 0xff;
  p[1] = (v >> 16) & 0xff;
  p[2] = (v >> 8) & 0xff;
  p[3] = v & 0xff;
}

static int chunk(FILE *f, const char *type, const unsigned char *data,
                 unsigned long len)
{
  unsigned char hdr[8], crcb[4];
  unsigned long crc;

  put32(hdr, len);
  memcpy(hdr + 4, type, 4);
  crc = crc32(0L, Z_NULL, 0);
  crc = crc32(crc, hdr + 4, 4);
  if (len)
    crc = crc32(crc, data, (uInt)len);
  put32(crcb, crc);
  if (fwrite(hdr, 1, 8, f) != 8)
    return -1;
  if (len && fwrite(data, 1, len, f) != len)
    return -1;
  return fwrite(crcb, 1, 4, f) == 4 ? 0 : -1;
}

int png_write(const char *path, int w, int h, int channels,
              const unsigned char *pixels)
{
  static const unsigned char sig[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
  unsigned char ihdr[13];
  size_t stride = (size_t)w * channels;
  size_t rawlen = (stride + 1) * h;
  unsigned char *raw, *z;
  uLongf zlen;
  FILE *f;
  int y, rc = -1;

  raw = malloc(rawlen);
  zlen = compressBound(rawlen);
  z = malloc(zlen);
  if (!raw || !z)
    goto out;
  for (y = 0; y < h; y++) {
    raw[y * (stride + 1)] = 0; /* filter: none */
    memcpy(raw + y * (stride + 1) + 1, pixels + y * stride, stride);
  }
  if (compress2(z, &zlen, raw, rawlen, 9) != Z_OK)
    goto out;

  put32(ihdr, w);
  put32(ihdr + 4, h);
  ihdr[8] = 8;                       /* bit depth */
  ihdr[9] = channels == 3 ? 2 : 0;   /* color type: RGB or gray */
  ihdr[10] = ihdr[11] = ihdr[12] = 0;

  f = fopen(path, "wb");
  if (!f)
    goto out;
  if (fwrite(sig, 1, 8, f) == 8 && chunk(f, "IHDR", ihdr, 13) == 0 &&
      chunk(f, "IDAT", z, zlen) == 0 && chunk(f, "IEND", NULL, 0) == 0)
    rc = 0;
  if (fclose(f) != 0)
    rc = -1;
out:
  free(raw);
  free(z);
  if (rc)
    fprintf(stderr, "png_write: failed to write %s\n", path);
  return rc;
}
