# Coda-C man pages.  Run from this folder, or from the top folder:  make man / make man-check
#
#   make man       regenerate the pages (man3/*.3coda-c) from ../coda-c.h and entries.txt, check that every
#                  example compiles and prints what its entry says, update ../docs/REFERENCE.md and pack the
#                  pages into coda-c-man3.txtar (plain text, diffs in git).  Needs python3 and gcc.  Maintainers only.
#   make check     regenerate into a scratch folder and fail if the committed txtar or REFERENCE.md is stale
#   make install   unpack the txtar into $(DESTDIR)$(PREFIX)/share/man (needs only awk)
#   make uninstall remove what install put there
#   make clean     remove the scratch folder
#
# The archive is reproducible: the date in the pages is the date of the last commit that touched
# ../coda-c.h or entries.txt and files are in sorted order, so regenerating with no change gives
# the same text.  'make check' ignores the .Dd date lines, because the date depends on git history
# (a checkout without history, or a regeneration before the commit, gives another day).  Set EPOCH=<seconds> to override the date.
 
.PHONY: default man check install uninstall clean

HEADER  = ../coda-c.h
CSRC    = ../coda-c.c
ENTRIES = entries.txt
ARCHIVE = coda-c-man3.txtar
REFERENCE = ../docs/REFERENCE.md
BUILD   = build
CHECKDIR= build-check

PREFIX ?= /usr
MANDIR ?= $(PREFIX)/share/man
PYTHON ?= python3
MKDIR  ?= mkdir -p

EPOCH ?= $(shell git log -1 --format=%ct -- $(HEADER) $(ENTRIES) 2>/dev/null)
ifeq ($(EPOCH),)
EPOCH := $(shell date +%s)
endif

# Compiling and running every example takes about a minute; 'make check EXAMPLES=' skips that.
EXAMPLES ?= --check-examples $(CSRC)

MANGEN = SOURCE_DATE_EPOCH=$(EPOCH) $(PYTHON) mangen.py --header $(HEADER) --entries $(ENTRIES) $(EXAMPLES)

default:
	@echo "targets: man  check  install  uninstall  clean   (see the top of this file)"

man: $(ENTRIES) $(HEADER) mangen.py
	rm -rf $(BUILD)
	$(MANGEN) --out $(BUILD) --txtar $(ARCHIVE)
	cp $(BUILD)/REFERENCE.md $(REFERENCE)
# use clean to remove, so man files layed out in build/
#	rm -rf $(BUILD)

check:
	rm -rf $(CHECKDIR) && $(MKDIR) $(CHECKDIR)
	$(MANGEN) --out $(CHECKDIR)/fresh --txtar $(CHECKDIR)/fresh.txtar
	diff -I '^\.Dd ' $(CHECKDIR)/fresh.txtar $(ARCHIVE) \
		|| { echo "$(ARCHIVE) is stale: run 'make man'"; exit 1; }
	diff $(CHECKDIR)/fresh/REFERENCE.md $(REFERENCE) \
		|| { echo "$(REFERENCE) is stale: run 'make man'"; exit 1; }
	rm -rf $(CHECKDIR)
	@echo "man pages are up to date"

# Split the archive on its "-- name --" lines. The text before the first marker is a comment.
install: $(ARCHIVE)
	$(MKDIR) $(DESTDIR)$(MANDIR)/man3
	awk -v d="$(DESTDIR)$(MANDIR)" '/^-- .* --$$/ { if (out) close(out); out = d "/" substr($$0, 4, length($$0) - 6); next } out { print > out }' $(ARCHIVE)

uninstall:
	sed -n 's|^-- \(.*\) --$$|$(DESTDIR)$(MANDIR)/\1|p' $(ARCHIVE) | xargs rm -f
	-rmdir $(DESTDIR)$(MANDIR)/man3 2>/dev/null

clean:
	rm -rf $(BUILD) $(CHECKDIR)
