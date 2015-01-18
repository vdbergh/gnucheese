## Makefile.am - Process with automake


if GTB
SUBDIRS =
else
SUBDIRS = gtb
endif

SUBDIRS += src eng

man6_MANS = gnucheese.man

gnucheese.man: gnucheese.pod
	pod2man -c "" -r "" -s 6 gnucheese.pod > gnucheese.man

EXTRA_DIST = gnucheese.pod

DISTCLEANFILES = *~ src/GCint.h
