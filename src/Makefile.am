AM_CFLAGS=-Wall -Werror -Wno-missing-braces -Wno-unused  -DHAVE_LIBGTB -DHAVE_GTB_PROBE_H 

LDADD=-lgtb

if !GTB
AM_CFLAGS+=-I ../gtb
AM_LDFLAGS=-L ../gtb
endif 

bin_PROGRAMS = gnucheese

gnucheese_SOURCES = attack.c bench.c bitboard.c board.c book.c cmd.c epd.c etable.c eval.c game.c genmove.c gtb.c \
 hash.c history.c\
 hung.c	ini.c init.c iterate.c kbpk.c kpk.c kppp_k.c kppp_kpp_.c krpkr.c krkp.c log.c main.c magic.c mainloop.c material.c move.c moveseq.c movelist.c null.c option.c \
 perft.c pgheader.c pin.c ptable.c\
 pgn.c piece.c polyglot.c protocol.c pst.c quiesce.c random.c search.c searchdata.c searchparams.c searchstats.c sig.c square.c solve.c sort.c\
 swap.c test.c timer.c ttable.c uci.c util.c attack.h bench.h bitboard.h board.h book.h cmd.h epd.h endgame.h etable.h eval.h game.h genmove.h gtb.h hash.h history.h hung.h ini.h init.h input.h iterate.h kppp_k.h kppp_kpp_.h kbpk.h kpk.h krpkr.h krkp.h lexpgn.h log.h\
 magic.h mainloop.h material.h move.h movelist.h moveseq.h null.h option.h perft.h pgheader.h pgn.h ptable.h piece.h pin.h polyglot.h protocol.h pst.h quiesce.h random.h search.h searchdata.h searchparams.h searchstats.h sig.h solve.h sort.h square.h swap.h test.h timer.h ttable.h uci.h util.h version.h lexpgn.l

if WIN32
gnucheese_SOURCES += input_win32.c
else
gnucheese_SOURCES += input.c
endif

if GIT
gnucheese_SOURCES += gitversion.c
gitversion.c: ../.git/HEAD ../.git/index
	echo "const char *gitversion = \"`git rev-parse HEAD`\";" > $@
endif

#keep config.h and GCint.h so that the Mingw makefile works out ouf the box

#EXTRA_DIST = MakefileMingw config.h GCint.h

CLEANFILES = gitversion.c
DISTCLEANFILES = *~
