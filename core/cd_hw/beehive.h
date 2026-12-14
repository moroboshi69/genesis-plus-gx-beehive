/* Beehive support for Genesis Plus GX. Copyright (c) 2026 Sean B. Moore.
   Released under the same licence as Genesis Plus GX (see LICENSE.txt). */
/***************************************************************************************
 *  Genesis Plus GX - Beehive (.hive) packs
 *
 *  A .hive file is a zip archive with every entry stored (uncompressed) and
 *  manifest.json as its first entry. Disc packs hold the CD's data track, every
 *  CD audio track as Ogg Vorbis, and the CD's table of contents:
 *  - "system": "megadrive" is an MSU-MD game: a cartridge ROM too, and the data
 *    track (if any) stored raw;
 *  - "system": "megacd" is a Sega CD game: no ROM, and the data track stored as
 *    seekable zstd.
 *  Format: https://github.com/moroboshi69/beehive (SPEC.md, sections 9 and 10).
 *
 *  This reads the archive directory and the manifest. The CD drive code
 *  (cdd.c) mounts the disc from it, reading each track as a slice of the pack
 *  through the libretro cdStream wrapper (libretro/beehive_stream.c).
 *
 *  Redistributions may not be sold, nor may they be used in a commercial
 *  product or activity. (Genesis Plus GX license; see LICENSE.txt.)
 ****************************************************************************************/

#ifndef _BEEHIVE_H_
#define _BEEHIVE_H_

#include <stddef.h>
#include <stdint.h>

#define BEEHIVE_OK            0
#define BEEHIVE_NOT_A_HIVE    1   /* not a zip, or no manifest.json first */
#define BEEHIVE_BROKEN        2   /* a hive, but unreadable; see err */

#define BEEHIVE_SYSTEM_SNES       0
#define BEEHIVE_SYSTEM_MEGADRIVE  1
#define BEEHIVE_SYSTEM_MEGACD     2

#define BEEHIVE_CODEC_RAW         0
#define BEEHIVE_CODEC_ZSTD        1   /* seekable zstd */

#define BEEHIVE_NAME_MAX      256
#define BEEHIVE_MAX_TRACKS    99

struct beehive_entry
{
  char     name[BEEHIVE_NAME_MAX];
  uint64_t offset;               /* of the entry's data in the pack */
  uint64_t size;
};

struct beehive_cd_track
{
  int      number;               /* 1-99 */
  int      audio;                /* 0 = data track (track 1 only) */
  int      start;                /* first sector (LBA) */
  int      end;                  /* one past the last sector */
  int      entry;                /* audio track's Ogg Vorbis entry, or -1 */
};

struct beehive
{
  char                    path[1024];
  struct beehive_entry   *entries;
  int                     count;

  int                     system;
  char                    title[BEEHIVE_NAME_MAX];
  int                     rom_entry;
  char                    rom_ext[8];        /* "md", "gen" */

  /* disc packs */
  int                     has_disc;
  int                     data_entry;        /* -1 for an audio-only disc */
  int                     data_codec;        /* BEEHIVE_CODEC_* */
  int                     sector_size;       /* 2048 or 2352 */
  int                     mode;              /* 1 or 2 */
  int                     data_sectors;
  struct beehive_cd_track toc[BEEHIVE_MAX_TRACKS];
  int                     tracks;            /* entries used in toc */
  int                     disc_end;          /* lead-out LBA */
};

/* Opens a pack and reads its manifest. Returns BEEHIVE_OK, or an error with a
   message for the user in err. Nothing to close on error. */
int  beehive_open(struct beehive *hv, const char *path, char *err, size_t err_size);
void beehive_close(struct beehive *hv);

/* Reads up to max bytes of entry i into buf; returns the bytes read, or -1. */
int64_t beehive_read_entry(const struct beehive *hv, int i, void *buf, int64_t max);

/* Is path a .hive file name? */
int  beehive_is_hive_name(const char *path);

/* The pack the loaded game came from (set by the frontend glue), or NULL. */
extern struct beehive *beehive_loaded;

#endif
