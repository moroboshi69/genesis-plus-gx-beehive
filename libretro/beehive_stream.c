/* Beehive support for Genesis Plus GX. Copyright (c) 2026 Sean B. Moore.
   Released under the same licence as Genesis Plus GX (see LICENSE.txt). */
/***************************************************************************************
 *  Genesis Plus GX - CD stream wrapper for Beehive (.hive) packs. See beehive_stream.h.
 *
 *  Redistributions may not be sold, nor may they be used in a commercial
 *  product or activity. (Genesis Plus GX license; see LICENSE.txt.)
 ****************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <streams/file_stream.h>
#include <streams/file_stream_transforms.h>

#include "beehive_stream.h"

#ifdef USE_LIBCHDR
#include <zstd.h>
#endif

beehive_stream *beehive_stream_open(const char *path)
{
  beehive_stream *s;
  RFILE *f = rfopen(path, "rb");
  if (!f)
    return NULL;
  s = (beehive_stream *)calloc(1, sizeof(*s));
  if (!s)
  {
    rfclose(f);
    return NULL;
  }
  s->file = f;
  return s;
}

beehive_stream *beehive_stream_open_slice(const char *path, int64_t base, int64_t size)
{
  beehive_stream *s = beehive_stream_open(path);
  if (!s)
    return NULL;
  s->slice = 1;
  s->base = base;
  s->size = size;
  if (rfseek(s->file, base, SEEK_SET) != 0)
  {
    beehive_stream_close(s);
    return NULL;
  }
  return s;
}

#ifdef USE_LIBCHDR
#define SEEK_TABLE_MAGIC   0x8F92EAB1u
#define SKIPPABLE_MAGIC    0x184D2A5Eu
#define FOOTER_SIZE        9
#define MAX_FRAMES         (1u << 22)
#define MAX_FRAME_SIZE     (16u << 20)

static uint32_t le32(const uint8_t *p)
{
  return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Reads exactly n bytes at offset `at` of the slice. */
static int read_at(beehive_stream *s, int64_t at, void *buf, int64_t n)
{
  return rfseek(s->file, s->base + at, SEEK_SET) == 0 && filestream_read(s->file, buf, n) == n;
}
#endif

beehive_stream *beehive_stream_open_zstd(const char *path, int64_t base, int64_t size)
{
#ifdef USE_LIBCHDR
  beehive_stream *s;
  uint8_t footer[FOOTER_SIZE], *table = NULL;
  uint32_t n, i, entry, biggest_packed = 0, biggest = 0;
  int64_t table_size;

  if (size < FOOTER_SIZE + 8)
    return NULL;
  s = beehive_stream_open_slice(path, base, size);
  if (!s)
    return NULL;
  s->zstd = 1;
  s->decoded = -1;

  /* footer: frame count, descriptor, magic */
  if (!read_at(s, size - FOOTER_SIZE, footer, FOOTER_SIZE) || le32(footer + 5) != SEEK_TABLE_MAGIC ||
      (footer[4] & 0x7C))
    goto fail;
  n = le32(footer);
  entry = (footer[4] & 0x80) ? 12 : 8;   /* with or without a checksum per frame */
  if (n == 0 || n > MAX_FRAMES)
    goto fail;
  table_size = 8 + (int64_t)n * entry + FOOTER_SIZE;
  if (table_size > size)
    goto fail;

  table = (uint8_t *)malloc((size_t)table_size);
  s->frame_at = (uint64_t *)malloc((n + 1) * sizeof(uint64_t));
  s->data_at = (uint64_t *)malloc((n + 1) * sizeof(uint64_t));
  if (!table || !s->frame_at || !s->data_at || !read_at(s, size - table_size, table, table_size) ||
      le32(table) != SKIPPABLE_MAGIC || le32(table + 4) != (uint32_t)(table_size - 8))
    goto fail;

  s->frame_at[0] = s->data_at[0] = 0;
  for (i = 0; i < n; i++)
  {
    uint32_t packed = le32(table + 8 + (size_t)i * entry);
    uint32_t data = le32(table + 12 + (size_t)i * entry);
    if (packed == 0 || data == 0 || data > MAX_FRAME_SIZE || packed > ZSTD_COMPRESSBOUND(data))
      goto fail;
    s->frame_at[i + 1] = s->frame_at[i] + packed;
    s->data_at[i + 1] = s->data_at[i] + data;
    if (packed > biggest_packed)
      biggest_packed = packed;
    if (data > biggest)
      biggest = data;
  }
  /* the frames fill the slice up to the seek table */
  if ((int64_t)s->frame_at[n] != size - table_size)
    goto fail;
  free(table);
  table = NULL;

  s->frames = n;
  s->size = (int64_t)s->data_at[n];
  s->packed = (uint8_t *)malloc(biggest_packed);
  s->frame = (uint8_t *)malloc(biggest);
  s->dctx = ZSTD_createDCtx();
  if (!s->packed || !s->frame || !s->dctx)
    goto fail;
  return s;

fail:
  free(table);
  beehive_stream_close(s);
  return NULL;
#else
  (void)path; (void)base; (void)size;
  return NULL;
#endif
}

#ifdef USE_LIBCHDR
/* Decodes the frame holding position pos; returns its index, or -1. */
static int64_t load_frame(beehive_stream *s, int64_t pos)
{
  uint32_t lo = 0, hi = s->frames;
  size_t packed, data;
  while (hi - lo > 1)
  {
    uint32_t mid = lo + (hi - lo) / 2;
    if ((int64_t)s->data_at[mid] <= pos)
      lo = mid;
    else
      hi = mid;
  }
  if (s->decoded == (int64_t)lo)
    return lo;
  s->decoded = -1;
  packed = (size_t)(s->frame_at[lo + 1] - s->frame_at[lo]);
  data = (size_t)(s->data_at[lo + 1] - s->data_at[lo]);
  if (!read_at(s, (int64_t)s->frame_at[lo], s->packed, (int64_t)packed) ||
      ZSTD_decompressDCtx((ZSTD_DCtx *)s->dctx, s->frame, data, s->packed, packed) != data)
    return -1;
  s->decoded = lo;
  return lo;
}
#endif

int beehive_stream_close(beehive_stream *s)
{
  int r;
  if (!s)
    return EOF;
  r = rfclose(s->file);
#ifdef USE_LIBCHDR
  if (s->dctx)
    ZSTD_freeDCtx((ZSTD_DCtx *)s->dctx);
#endif
  free(s->frame_at);
  free(s->data_at);
  free(s->packed);
  free(s->frame);
  free(s);
  return r;
}

size_t beehive_stream_read(void *buf, size_t size, size_t count, beehive_stream *s)
{
  int64_t want, got;
  if (!s->slice)
    return rfread(buf, size, count, s->file);
  if (!size || !count || s->pos >= s->size)
    return 0;
  want = (int64_t)(size * count);
  if (want > s->size - s->pos)
    want = s->size - s->pos;
#ifdef USE_LIBCHDR
  if (s->zstd)
  {
    uint8_t *out = (uint8_t *)buf;
    got = 0;
    while (got < want)
    {
      int64_t f = load_frame(s, s->pos), at, n;
      if (f < 0)
        break;
      at = s->pos - (int64_t)s->data_at[f];
      n = (int64_t)(s->data_at[f + 1] - s->data_at[f]) - at;
      if (n > want - got)
        n = want - got;
      memcpy(out + got, s->frame + at, (size_t)n);
      got += n;
      s->pos += n;
    }
    return (size_t)(got / (int64_t)size);
  }
#endif
  got = filestream_read(s->file, buf, want);
  if (got <= 0)
    return 0;
  s->pos += got;
  return (size_t)(got / (int64_t)size);
}

int beehive_stream_seek(beehive_stream *s, int64_t offset, int whence)
{
  int64_t to;
  if (!s->slice)
    return rfseek(s->file, offset, whence);
  switch (whence)
  {
    case SEEK_SET: to = offset; break;
    case SEEK_CUR: to = s->pos + offset; break;
    case SEEK_END: to = s->size + offset; break;
    default: return -1;
  }
  if (to < 0 || to > s->size)
    return -1;
  if (!s->zstd && rfseek(s->file, s->base + to, SEEK_SET) != 0)
    return -1;
  s->pos = to;
  return 0;
}

int64_t beehive_stream_tell(beehive_stream *s)
{
  return s->slice ? s->pos : rftell(s->file);
}

char *beehive_stream_gets(char *buf, size_t len, beehive_stream *s)
{
  /* Only cue sheets are read line by line, and they are whole files. */
  return s->slice ? NULL : rfgets(buf, (int)len, s->file);
}

RFILE *beehive_stream_file(beehive_stream *s)
{
  return s ? s->file : NULL;
}
