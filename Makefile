# Makefile for GnuCheese (requires GNU make)
#
#   make                    build src/gnucheese (src/gnucheese.exe on Windows)
#   make install            install under PREFIX (default /usr/local)
#   make clean              remove everything that was built
#
# Variables that can be set on the command line, for example
#   make CFLAGS="-g -O0"
#   make CC=clang
#   make WARNINGS=-Wall                 do not treat warnings as errors
#   make CC=x86_64-w64-mingw32-gcc      cross compile for Windows
#   make SYSTEM_GTB=yes                 use the system's libgaviotatb

CC       = gcc
AR       = ar
CFLAGS   = -g -O2
WARNINGS = -Wall -Werror -Wno-missing-braces -Wno-unused
INSTALL  = install

SYSTEM_GTB = no

PREFIX  = /usr/local
BINDIR  = $(PREFIX)/bin
DATADIR = $(PREFIX)/share
MANDIR  = $(DATADIR)/man
ENGDIR  = $(DATADIR)/games/plugins/uci
DESTDIR =

# Do not use the built-in rules. In particular src/lexpgn.c should not be
# regenerated just because of its time stamp. Use "make lexer" for that.
MAKEFLAGS += -r

SRC := $(filter-out src/input.c src/input_win32.c src/gitversion.c, \
         $(wildcard src/*.c))
LIBS = -lm

ifneq (,$(findstring mingw,$(shell $(CC) -dumpmachine)))
  EXE     = src/gnucheese.exe
  SRC    += src/input_win32.c
  LDFLAGS = -static
else
  EXE     = src/gnucheese
  SRC    += src/input.c
  THREADS = -pthread
endif

SRC_FLAGS = $(WARNINGS) $(THREADS) -DHAVE_LIBGTB -DHAVE_GTB_PROBE_H

# In a git checkout the commit becomes part of the version.
ifneq (,$(wildcard .git))
  GITVERSION := $(shell git rev-parse HEAD 2>/dev/null)
endif
ifneq (,$(GITVERSION))
  SRC       += src/gitversion.c
  SRC_FLAGS += -DGIT
endif

GTB_SRC := $(wildcard gtb/*.c gtb/*/*.c gtb/*/*/*.c)
GTB_FLAGS = -Igtb/sysport -Igtb/compression -Igtb/compression/liblzf \
            -Igtb/compression/zlib -Igtb/compression/lzma \
            -Igtb/compression/huffman -DZ_PREFIX

ifeq ($(SYSTEM_GTB),yes)
  LIBS := -lgaviotatb $(LIBS)
else
  SRC_FLAGS += -Igtb
  GTB_LIB = gtb/libgtb.a
endif

OBJ     := $(SRC:.c=.o)
GTB_OBJ := $(GTB_SRC:.c=.o)

all: $(EXE) gnucheese.man

$(EXE): $(OBJ) $(GTB_LIB)
	$(CC) $(CFLAGS) $(THREADS) $(LDFLAGS) -o $@ $^ $(LIBS)

gtb/libgtb.a: $(GTB_OBJ)
	rm -f $@
	$(AR) rcs $@ $^

src/%.o: src/%.c Makefile
	$(CC) $(SRC_FLAGS) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

gtb/%.o: gtb/%.c Makefile
	$(CC) $(GTB_FLAGS) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

# Only rewritten when the commit has changed.
src/gitversion.c: FORCE
	@echo 'const char *gitversion = "$(GITVERSION)";' > $@.tmp
	@if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

gnucheese.man: gnucheese.pod
	pod2man -c "" -r "" -s 6 $< > $@

lexer:
	flex -o src/lexpgn.c src/lexpgn.l

install: all
	$(INSTALL) -d $(DESTDIR)$(BINDIR) $(DESTDIR)$(MANDIR)/man6 $(DESTDIR)$(ENGDIR)
	$(INSTALL) -m 755 $(EXE) $(DESTDIR)$(BINDIR)
	$(INSTALL) -m 644 gnucheese.man $(DESTDIR)$(MANDIR)/man6/gnucheese.6
	$(INSTALL) -m 644 eng/GnuCheese.eng $(DESTDIR)$(ENGDIR)

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(notdir $(EXE))
	rm -f $(DESTDIR)$(MANDIR)/man6/gnucheese.6
	rm -f $(DESTDIR)$(ENGDIR)/GnuCheese.eng

clean:
	rm -f src/*.o src/*.d src/gnucheese src/gnucheese.exe src/gitversion.c
	rm -f $(GTB_OBJ) $(GTB_OBJ:.o=.d) gtb/libgtb.a gnucheese.man

FORCE:

.PHONY: all lexer install uninstall clean FORCE

-include $(OBJ:.o=.d) $(GTB_OBJ:.o=.d)
