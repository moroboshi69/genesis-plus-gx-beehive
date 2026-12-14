# Genesis Plus GX Beehive

This fork of the Genesis Plus GX libretro core also plays **Beehive packs** (`.hive`), made
with the [Beehive packager](https://github.com/moroboshi69/beehive) (format: its `SPEC.md`,
sections 9 and 10). Everything else is stock Genesis Plus GX.

- **MSU-MD packs**: a game's `.md` ROM and its CD audio, compressed to Ogg Vorbis, in one file.
- **Sega CD packs**: a disc's data track compressed with seekable zstd and its CD audio as
  Ogg Vorbis, in one file. The core boots it as a Sega CD, just like the `.chd`. Multi-disc
  games work with an `.m3u` list of packs.
- Load a `.hive` like any other game. Both kinds need a Sega CD BIOS (`bios_CD_U.bin`,
  `bios_CD_E.bin` or `bios_CD_J.bin`) in the system folder.
- The core is named "Genesis Plus GX Beehive" (`genesis_plus_gx_beehive_libretro`), so it
  installs alongside the stock core.
- Builds for ARM64 Linux handhelds and Android come from CI (`.github/workflows/beehive.yml`).
- Tests: `make -C tests check` (no BIOS or real game needed; see `tests/beehive_test.c`).

Where the code is: `core/cd_hw/beehive.c` reads the pack; `cdd_load_hive` in
`core/cd_hw/cdd.c` mounts its disc (`cdd_load` calls it for a Sega CD pack);
`libretro/beehive_stream.c` reads each track as a slice of the pack, decoding a compressed
data track one zstd frame at a time; `load_archive` in `libretro/libretro.c` loads an MSU-MD
pack's ROM.

The Beehive support is by Sean B. Moore (2026) and, like the rest of the core, is under the
Genesis Plus GX licence (`LICENSE.txt`): free, but not for commercial use.

----

[![Build Status](https://travis-ci.org/libretro/Genesis-Plus-GX.svg?branch=master)](https://travis-ci.org/libretro/Genesis-Plus-GX)
[![Build status](https://ci.appveyor.com/api/projects/status/d72k6bipi13o15v4/branch/master?svg=true)](https://ci.appveyor.com/project/bparker06/genesis-plus-gx/branch/master)


Genesis Plus GX is an open-source Sega 8/16 bit emulator focused on accuracy and portability. Initially ported and developped on Gamecube / Wii consoles through [libogc / devkitPPC](http://sourceforge.net/projects/devkitpro/), this emulator is now available on many other platforms through various frontends such as:

* [Retroarch (libretro)](http://www.libretro.com)

* [Bizhawk](http://tasvideos.org/Bizhawk.html)

* [OpenEmu](http://openemu.org/)

----

The source code, initially based on Genesis Plus 1.2a by [Charles MacDonald](http://www.techno-junk.org/ ) has been heavily modified & enhanced, with respect to original goals and design, in order to improve emulation accuracy as well as adding support for new peripherals, cartridge or console hardware and many other exciting [features](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/wiki/Features.md).

The result is that Genesis Plus GX is now more a continuation of the original project than a simple port, providing very accurate emulation and [100% compatibility](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/wiki/Compatibility.md) with Genesis / Mega Drive, Sega/Mega CD, Master System, Game Gear & SG-1000 released software (including all unlicensed or pirate known dumps), also emulating backwards compatibility modes when available. All the people who contributed (directly or indirectly) to this project are listed on the [Credits](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/wiki/Credits.md) page.

----

Multi-platform sourcecode (core), which is made available for use under a specific non-commercial [license](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/LICENSE.txt), is maintained on [Bitbucket](https://bitbucket.org/eke/genesis-plus-gx/src/) / [Github](https://github.com/ekeeke/Genesis-Plus-GX) so that other Genesis Plus ports can benefit of it, as I really wish this emulator becomes a reference for _portable_ and _accurate_ Sega 8/16-bit emulation. If you ported this emulator to other platforms or need help porting it, feel free to contact me.

----

Latest official Gamecube / Wii standalone port (screenshots below) is available [here](https://github.com/ekeeke/Genesis-Plus-GX/tree/master/builds). Be sure to check the included [user manual](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/gx/docs/README.pdf) first. A [startup guide](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/wiki/Getting%20Started.md) and a [FAQ](https://github.com/ekeeke/Genesis-Plus-GX/blob/master/wiki/Frequently%20Asked%20Questions.md) are also available.

![MainMenu.png](https://bitbucket.org/repo/7AjE6M/images/3565283297-MainMenu.png)
![menu_load.png](https://bitbucket.org/repo/7AjE6M/images/164055790-menu_load.png)

![RomBrowser.png](https://bitbucket.org/repo/7AjE6M/images/1972035547-RomBrowser.png)
![CtrlMenu.png](https://bitbucket.org/repo/7AjE6M/images/2283464354-CtrlMenu.png)

----

You can also test latest compiled builds for Gamecube / Wii and Retroarch (Windows 32-bit version only) by downloading them from [here](https://github.com/ekeeke/Genesis-Plus-GX/tree/master/builds).

----

[![btn_donate_LG.gif](https://www.paypalobjects.com/en_US/i/btn/btn_donate_LG.gif)](https://www.paypal.com/cgi-bin/webscr?cmd=_s-xclick&hosted_button_id=2966212) If you like this project and want to show your appreciation, Paypal donations are always welcomed.
