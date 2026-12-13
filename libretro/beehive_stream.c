/***************************************************************************************
 *  Genesis Plus GX - CD stream wrapper for Beehive (.hive) packs. See beehive_stream.h.
 *
 *  Redistributions may not be sold, nor may they be used in a commercial
 *  product or activity. (Genesis Plus GX license; see LICENSE.txt.)
 ****************************************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include <streams/file_stream.h>
#include <streams/file_stream_transforms.h>

#include "beehive_stream.h"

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

int beehive_stream_close(beehive_stream *s)
{
  int r;
  if (!s)
    return EOF;
  r = rfclose(s->file);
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
  if (rfseek(s->file, s->base + to, SEEK_SET) != 0)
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
