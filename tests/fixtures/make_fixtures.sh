#!/bin/sh
# Rebuilds the test packs in this folder. None holds a real game: the ROM is
# 16 KB of zeros with a label, and the discs are the beehive packager's fake
# test discs (tones made by its tests/fixtures/make_test_disc.py).
#
#   audio-disc.hive  2 audio tracks, no data track (like most MSU-MD discs)
#   data-disc.hive   a data track, then 3 audio tracks with pregaps
#   snes.hive        audio-disc.hive relabelled "snes": must be refused
#   bad-length.hive  audio-disc.hive with track 2 one sector short: refused
#
# Usage: make_fixtures.sh /path/to/beehive-repo   (needs its release build)
set -e
BEEHIVE="$1"
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(mktemp -d)
python3 -I - "$WORK" <<'PY'
import sys
rom = bytearray(16 * 1024)
label = b"BEEHIVE TEST - NOT A REAL MEGA DRIVE ROM"
rom[0x100:0x100 + len(label)] = label
for name in ("Audio Disc", "Data Disc"):
    open(f"{sys.argv[1]}/{name}.md", "wb").write(rom)
PY
cp "$BEEHIVE/packager/tests/fixtures/test-disc-audio.chd" "$WORK/Audio Disc.chd"
cp "$BEEHIVE/packager/tests/fixtures/test-disc.chd" "$WORK/Data Disc.chd"
"$BEEHIVE/target/release/beehive" pack "$WORK/Audio Disc.md" -o "$HERE/audio-disc.hive"
"$BEEHIVE/target/release/beehive" pack "$WORK/Data Disc.md" -o "$HERE/data-disc.hive"
python3 -I - "$HERE" <<'PY'
import sys, zipfile
here = sys.argv[1]
def variant(out, change):
    src = zipfile.ZipFile(f"{here}/audio-disc.hive")
    with zipfile.ZipFile(f"{here}/{out}", "w", zipfile.ZIP_STORED) as dst:
        for info in src.infolist():
            data = src.read(info)
            if info.filename == "manifest.json":
                data = change(data.decode()).encode()
            dst.writestr(zipfile.ZipInfo(info.filename, (1980, 1, 1, 0, 0, 0)), data)
variant("snes.hive", lambda m: m.replace('"system": "megadrive"', '"system": "snes"'))
variant("bad-length.hive", lambda m: m.replace('"samples": 35280', '"samples": 34692'))
PY
rm -rf "$WORK"
