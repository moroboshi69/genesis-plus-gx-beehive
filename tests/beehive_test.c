/***************************************************************************************
 *  Genesis Plus GX - Beehive (.hive) pack tests.
 *
 *  Links the libretro core's own objects and mounts the test packs in
 *  tests/fixtures (fake discs, no real game; see make_fixtures.sh) through the
 *  same code the core uses: the manifest reader, the libretro loader hook, and
 *  the CD drive's cdd_load_hive. The audio checks decode each track through its
 *  slice of the pack and count the test tone's cycles, so a wrong offset, a
 *  wrong length or a leaked pregap shows up as a wrong pitch or duration.
 *
 *  No BIOS is needed: nothing here boots the game.
 *
 *  Build and run: make -C tests check
 ****************************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "shared.h"
#include "beehive.h"
#include "libretro.h"

extern retro_log_printf_t log_cb;
extern int load_archive(char *filename, unsigned char *buffer, int maxsize, char *extension);

static int failures;
static char fixtures[1024];

#define CHECK(cond) do { if (!(cond)) { printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static const char *fixture(const char *name)
{
  static char path[4][1100];
  static int next;
  char *p = path[next++ & 3];
  sprintf(p, "%s/%s", fixtures, name);
  return p;
}

static void quiet_log(enum retro_log_level level, const char *fmt, ...)
{
  (void)level;
  (void)fmt;
}

static char last_message[256];

static bool environment(unsigned cmd, void *data)
{
  if (cmd == RETRO_ENVIRONMENT_SET_MESSAGE)
  {
    strncpy(last_message, ((const struct retro_message *)data)->msg, sizeof(last_message) - 1);
    return true;
  }
  return false;
}

/* Decodes a mounted Vorbis track and counts the left channel's cycles. */
static long count_cycles(int track, long *frames)
{
  static char pcm[4096];
  OggVorbis_File *vf = &cdd.toc.tracks[track].vf;
  long cycles = 0;
  int prev = 0, bitstream = 0;
  *frames = 0;
  if (ov_pcm_seek(vf, 0))
    return -1;
  for (;;)
  {
    long i, got = ov_read(vf, pcm, sizeof(pcm), &bitstream);
    if (got <= 0)
      break;
    for (i = 0; i + 3 < got; i += 4)
    {
      int left = (short)((unsigned char)pcm[i] | (pcm[i + 1] << 8));
      /* a cycle is a swing from below -300 to above +300 */
      if (left > 300)
      {
        if (prev < 0)
          cycles++;
        prev = 1;
      }
      else if (left < -300)
        prev = -1;
    }
    *frames += got / 4;
  }
  return cycles;
}

static int near(long got, long want)
{
  return got >= want - want / 50 - 2 && got <= want + want / 50 + 2;
}

static void audio_only_disc(void)
{
  struct beehive hv;
  char err[256];
  char header[0x210];
  long frames;
  unsigned char rom[16384 + 1];

  printf("audio-only disc\n");
  if (beehive_open(&hv, fixture("audio-disc.hive"), err, sizeof(err)) != BEEHIVE_OK)
  {
    printf("  FAIL: can't open audio-disc.hive: %s\n", err);
    failures++;
    return;
  }
  CHECK(hv.system == BEEHIVE_SYSTEM_MEGADRIVE);
  CHECK(!strcmp(hv.title, "Audio Disc"));
  CHECK(!strcmp(hv.rom_ext, "md"));
  CHECK(hv.data_entry == -1);
  CHECK(hv.tracks == 2);
  CHECK(hv.toc[0].audio && hv.toc[0].start == 0 && hv.toc[0].end == 30);
  CHECK(hv.toc[1].audio && hv.toc[1].start == 30 && hv.toc[1].end == 90);
  CHECK(hv.disc_end == 90);

  CHECK(beehive_read_entry(&hv, hv.rom_entry, rom, sizeof(rom)) == 16384);
  CHECK(!memcmp(rom + 0x100, "BEEHIVE TEST", 12));

  memset(header, 0x55, sizeof(header));
  if (cdd_load_hive(&hv, header) != 1)
  {
    printf("  FAIL: can't mount the disc\n");
    failures++;
    beehive_close(&hv);
    return;
  }
  CHECK(cdd.loaded == HW_ADDON_MEGACD);
  CHECK(cdd.sectorSize == 0);
  CHECK(cdd.toc.last == 2);
  CHECK(cdd.toc.tracks[0].type == 0);
  CHECK(cdd.toc.tracks[0].start == 0 && cdd.toc.tracks[0].end == 30);
  CHECK(cdd.toc.tracks[1].start == 30 && cdd.toc.tracks[1].end == 90);
  CHECK(cdd.toc.tracks[0].offset == 0 && cdd.toc.tracks[1].offset == 30 * 588);
  CHECK(cdd.toc.end == 90 && cdd.toc.tracks[2].start == 90);
  CHECK(header[0] == 0x55);          /* no data track: header untouched */

  /* track 1: 0.4 s of 220 Hz; track 2: 0.8 s of 880 Hz */
  CHECK(near(count_cycles(0, &frames), 88));
  CHECK(frames == 30 * 588);
  CHECK(near(count_cycles(1, &frames), 704));
  CHECK(frames == 60 * 588);

  cdd_unload();
  CHECK(cdd.loaded == 0);
  beehive_close(&hv);
}

static void data_disc(void)
{
  struct beehive hv;
  char err[256];
  char header[0x210];
  unsigned char sector[2048];
  long frames;
  int i, ok;

  printf("disc with a data track\n");
  if (beehive_open(&hv, fixture("data-disc.hive"), err, sizeof(err)) != BEEHIVE_OK)
  {
    printf("  FAIL: can't open data-disc.hive: %s\n", err);
    failures++;
    return;
  }
  CHECK(hv.data_entry >= 0 && hv.sector_size == 2048 && hv.mode == 1 && hv.data_sectors == 40);
  CHECK(hv.tracks == 4 && !hv.toc[0].audio);

  if (cdd_load_hive(&hv, header) != 1)
  {
    printf("  FAIL: can't mount the disc\n");
    failures++;
    beehive_close(&hv);
    return;
  }
  CHECK(cdd.sectorSize == 2048);
  CHECK(cdd.toc.tracks[0].type == 1);   /* TYPE_MODE1 */
  CHECK(!memcmp(header, "SEGADISCSYSTEM", 14));
  CHECK(cdd.toc.last == 4);
  CHECK(cdd.toc.tracks[0].start == 0 && cdd.toc.tracks[0].end == 40);
  CHECK(cdd.toc.tracks[1].start == 190 && cdd.toc.tracks[1].end == 265);
  CHECK(cdd.toc.tracks[2].start == 303 && cdd.toc.tracks[2].end == 348);
  CHECK(cdd.toc.tracks[3].start == 348 && cdd.toc.tracks[3].end == 446);
  CHECK(cdd.toc.end == 446 && cdd.toc.tracks[4].start == 446);

  /* a data sector read the way cdd_read_data does: seek, then read */
  CHECK(cdStreamSeek(cdd.toc.tracks[0].fd, 5 * 2048, SEEK_SET) == 0);
  CHECK(cdStreamRead(sector, 2048, 1, cdd.toc.tracks[0].fd) == 1);
  for (i = 0, ok = 1; i < 2048; i++)
    ok &= sector[i] == ((5 * 7 + i) & 0xFF);
  CHECK(ok);

  /* track 2: 1.0 s of 440 Hz; track 3: 0.6 s of 660 Hz, with its 110 Hz
     pregap left out; track 4 is a chord, so only its length is checked */
  CHECK(near(count_cycles(1, &frames), 440));
  CHECK(frames == 75 * 588);
  CHECK(near(count_cycles(2, &frames), 396));
  CHECK(frames == 45 * 588);
  count_cycles(3, &frames);
  CHECK(frames == 98 * 588);

  cdd_unload();
  beehive_close(&hv);
}

static void refusals(void)
{
  struct beehive hv;
  char err[256];
  char header[0x210];

  printf("packs the core refuses\n");
  CHECK(beehive_open(&hv, fixture("snes.hive"), err, sizeof(err)) == BEEHIVE_BROKEN);
  CHECK(strstr(err, "Snes9x Beehive") != NULL);
  CHECK(beehive_open(&hv, fixture("bad-length.hive"), err, sizeof(err)) == BEEHIVE_BROKEN);
  CHECK(strstr(err, "length") != NULL);
  CHECK(beehive_open(&hv, fixture("make_fixtures.sh"), err, sizeof(err)) == BEEHIVE_NOT_A_HIVE);
  CHECK(beehive_open(&hv, fixture("missing.hive"), err, sizeof(err)) == BEEHIVE_NOT_A_HIVE);

  /* the CD loader leaves .hive files to cdd_load_hive */
  CHECK(cdd_load((char *)fixture("audio-disc.hive"), header) == 0);
  CHECK(cdd.loaded == 0);
}

static void loader_hook(void)
{
  static unsigned char buffer[0x800000];
  char extension[4] = "";
  int n;

  printf("libretro loader\n");
  n = load_archive((char *)fixture("audio-disc.hive"), buffer, sizeof(buffer), extension);
  CHECK(n == 16384);
  CHECK(!strcmp(extension, "md"));
  CHECK(!memcmp(buffer + 0x100, "BEEHIVE TEST", 12));
  CHECK(beehive_loaded != NULL && beehive_loaded->tracks == 2);

  last_message[0] = 0;
  n = load_archive((char *)fixture("snes.hive"), buffer, sizeof(buffer), extension);
  CHECK(n == 0);
  CHECK(beehive_loaded == NULL);
  CHECK(strstr(last_message, "Snes9x Beehive") != NULL);

  /* the core loading its own files (BIOS, lock-on) must not open a pack */
  n = load_archive((char *)fixture("audio-disc.hive"), buffer, 0x40000, extension);
  CHECK(beehive_loaded == NULL);
}

int main(int argc, char **argv)
{
  if (argc != 2)
  {
    printf("usage: %s FIXTURES_DIR\n", argv[0]);
    return 2;
  }
  strncpy(fixtures, argv[1], sizeof(fixtures) - 1);
  log_cb = quiet_log;
  retro_set_environment(environment);

  audio_only_disc();
  data_disc();
  refusals();
  loader_hook();

  if (failures)
  {
    printf("%d check(s) failed\n", failures);
    return 1;
  }
  printf("all Beehive checks passed\n");
  return 0;
}
