/* Beehive support for Genesis Plus GX. Copyright (c) 2026 Sean B. Moore.
   Released under the same licence as Genesis Plus GX (see LICENSE.txt). */
/***************************************************************************************
 *  Genesis Plus GX - CD stream wrapper for Beehive (.hive) packs.
 *
 *  Replaces the libretro build's cdStream (a bare RFILE, see osd.h) with a
 *  small wrapper that is either a whole file, behaving exactly as before, or
 *  a slice of one: a track stored inside a .hive pack, which then reads, seeks
 *  and reports its size as if it were a file of its own. The CD drive code and
 *  the Vorbis decoder need no other change to play a pack's tracks.
 *
 *  A slice can also be seekable zstd (a Sega CD pack's data track): independent
 *  zstd frames followed by a seek table that gives each frame's compressed and
 *  decompressed size. It then reads as the decompressed data, one frame decoded
 *  at a time. Everything it needs is allocated when it is opened.
 *
 *  Redistributions may not be sold, nor may they be used in a commercial
 *  product or activity. (Genesis Plus GX license; see LICENSE.txt.)
 ****************************************************************************************/

#ifndef _BEEHIVE_STREAM_H_
#define _BEEHIVE_STREAM_H_

#include <stddef.h>
#include <stdint.h>
#include <streams/file_stream.h>

typedef struct beehive_stream
{
  RFILE   *file;
  int      slice;    /* 0: the whole file, passed through */
  int64_t  base;     /* slice: where it starts in the file */
  int64_t  size;     /* slice: its length (decompressed, for zstd) */
  int64_t  pos;      /* slice: position within it (decompressed, for zstd) */

  /* seekable zstd slice */
  int       zstd;
  uint32_t  frames;
  uint64_t *frame_at;   /* frames + 1 offsets of each frame in the slice */
  uint64_t *data_at;    /* frames + 1 offsets of each frame's data */
  uint8_t  *packed;     /* one compressed frame */
  uint8_t  *frame;      /* one decompressed frame */
  int64_t   decoded;    /* the frame in `frame`, or -1 */
  void     *dctx;
} beehive_stream;

beehive_stream *beehive_stream_open(const char *path);
beehive_stream *beehive_stream_open_slice(const char *path, int64_t base, int64_t size);
/* A seekable zstd slice; NULL if it isn't one, or the core was built without zstd. */
beehive_stream *beehive_stream_open_zstd(const char *path, int64_t base, int64_t size);
int      beehive_stream_close(beehive_stream *s);
size_t   beehive_stream_read(void *buf, size_t size, size_t count, beehive_stream *s);
int      beehive_stream_seek(beehive_stream *s, int64_t offset, int whence);
int64_t  beehive_stream_tell(beehive_stream *s);
char    *beehive_stream_gets(char *buf, size_t len, beehive_stream *s);

/* The underlying file of a whole-file stream, for libchdr (which takes an RFILE). */
RFILE   *beehive_stream_file(beehive_stream *s);

#define cdStream             beehive_stream
#define cdStreamOpen(fname)  beehive_stream_open(fname)
#define cdStreamClose        beehive_stream_close
#define cdStreamRead         beehive_stream_read
#define cdStreamSeek         beehive_stream_seek
#define cdStreamTell         beehive_stream_tell
#define cdStreamGets         beehive_stream_gets

#endif
