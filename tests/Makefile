# Beehive (.hive) regression tests. "make check" builds the libretro core's
# objects, links them into beehive_test, and runs it on tests/fixtures.
#
# Anything after "make check" is passed to the core's build, e.g.
#   make -C tests check CC=x86_64-w64-mingw32-gcc platform=win

ROOT := ..
CORE_MAKE = $(MAKE) -s --no-print-directory -C $(ROOT) -f Makefile.libretro
# The core's own object list and compiler flags (GIT_VERSION left out: the
# test doesn't need it, and its quoting doesn't survive a round trip).
OBJECTS = $(addprefix $(ROOT)/,$(patsubst ./%,%,$(patsubst OBJECTS=%,%,$(shell $(CORE_MAKE) print-OBJECTS))))
CORE_FLAG = $(patsubst $(1)=%,%,$(shell $(CORE_MAKE) GIT_VERSION='" unknown"' print-$(1)))
CORE_CFLAGS = $(subst -I./,-I$(ROOT)/,$(call CORE_FLAG,CFLAGS) $(call CORE_FLAG,LIBRETRO_CFLAGS))

ifeq ($(OS),Windows_NT)
   EXE := .exe
else ifneq ($(findstring mingw,$(CC)),)
   EXE := .exe
endif

all: beehive_test$(EXE)

core:
	$(MAKE) -C $(ROOT) -f Makefile.libretro

beehive_test$(EXE): beehive_test.c core
	$(CC) -o $@ beehive_test.c $(CORE_CFLAGS) -Wall -Wdeclaration-after-statement $(OBJECTS) -lm

check: all
	./beehive_test$(EXE) fixtures

clean:
	rm -f beehive_test beehive_test.exe

.PHONY: all core check clean
