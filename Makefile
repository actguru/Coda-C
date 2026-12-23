# Apple, Linux, Windows (has install issues)

.PHONY: default all clean install install-man uninstall test check man man-check

VERSION = 4.4
MAJOR   = 4
COMPAT  = 4.4
MACMIN  = 10.8

UNAME := $(shell uname)
ARCMD = ar q
OSCF  =
LIBSUF= so.$(VERSION)
LDL   =

# Compiler: respect CC from the environment or command line; otherwise gcc (clang on Apple).
ifeq ($(origin CC),default)
  ifeq ($(UNAME), Darwin)
    CC = clang
  else
    CC = gcc
  endif
endif

ifeq ($(UNAME), Darwin)
OSCF = -mmacosx-version-min=$(MACMIN)
LIBSUF= $(MAJOR).dylib
ARCMD = libtool -static -o
ifeq ($(PREFIX),)
PREFIX := /usr/local
endif
else ifeq ($(UNAME), Linux)
LDL = -ldl
endif

ifeq ($(PREFIX),)
PREFIX := /usr
endif

# lib or lib64 -- linux
ifeq ($(LIB),)
LIB := lib
endif

# Only announce the configuration when building, not for clean/install/test.
ifneq ($(filter default all,$(or $(MAKECMDGOALS),default)),)
$(info Library: libcoda-c   Version $(VERSION), Major $(MAJOR), Compatible $(COMPAT), PREFIX $(PREFIX), CC $(CC))
endif

default: all

CFILES = coda-c.c

OFILES = $(CFILES:.c=.o)

# CFLAGS, CPPFLAGS and LDFLAGS can be overridden or extended from the command line or
# environment (e.g. make CFLAGS="-O2 -g"); the flags the build needs are always added.
CFLAGS ?= -g0 -O1 -Wall -Wextra -Wfatal-errors
override CFLAGS += $(OSCF) -fPIC -std=gnu17

THELIB = libcoda-c

ARCHIVE = $(THELIB).$(LIBSUF)

HEADER = coda-c.h

# Rebuild objects when the header changes.
$(OFILES): $(HEADER)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# The library uses libm (llround), so link it in; programs then need only -lcoda-c.
$(ARCHIVE): $(OFILES)
ifeq ($(UNAME), Darwin)
	$(CC) -dynamiclib -compatibility_version $(COMPAT) -current_version $(VERSION) \
	-install_name $(PREFIX)/$(LIB)/$(ARCHIVE) -headerpad_max_install_names \
	-o $(ARCHIVE) $(OSCF) $(LDFLAGS) $(OFILES) -lm
	ln -s -f $(ARCHIVE) $(THELIB).dylib
else
	$(CC) -shared -o $(ARCHIVE) -Wl,-soname,$(THELIB).so.$(MAJOR) $(LDFLAGS) $(OFILES) -lm
	ln -s -f $(ARCHIVE) $(THELIB).so
	ln -s -f $(ARCHIVE) $(THELIB).so.$(MAJOR)
endif

UTIL = coda-h

# Link through the unversioned name so the binary records the soname, not the full
# version; the rpath lets ./coda-h run from the build folder before installing.
$(UTIL): coda-h.c $(HEADER) $(ARCHIVE)
ifeq ($(UNAME), Darwin)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) coda-h.c -o $(UTIL) -L. -lcoda-c -lm -Wl,-rpath,@executable_path
else
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) coda-h.c -o $(UTIL) -L. -lcoda-c -lm $(LDL) -Wl,-rpath,'$$ORIGIN'
endif

MANFILE = coda-h.1coda-c

all: $(ARCHIVE) $(UTIL)

# Run the regression suite (AddressSanitizer + UBSan); see test/Makefile.
test check:
	$(MAKE) -C test check
 
# Man pages: see man/Makefile.  'make man' regenerates man/coda-c-man3.txtar (maintainers),
# 'make man-check' fails if it is stale.  'make install-man' unpacks it.
man:
	$(MAKE) -C man man EXAMPLES=

man-check:
	$(MAKE) -C man check EXAMPLES=

clean:
	rm -f $(OFILES) $(ARCHIVE) $(THELIB).dylib
	rm -f $(THELIB).so $(THELIB).so.$(MAJOR)
	rm -f $(UTIL) $(UTIL).o $(UTIL).exe # man clean ?

# Installed files belong to whoever runs 'make install' (root under sudo), not to whoever built them.
INSTALL         ?= install
INSTALL_PROGRAM ?= $(INSTALL) -m 755
INSTALL_DATA    ?= $(INSTALL) -m 644

MKDIR   ?= mkdir -p

install: $(ARCHIVE) $(HEADER) $(UTIL) $(MANFILE)
	$(MKDIR)              $(DESTDIR)$(PREFIX)/$(LIB)/
	$(INSTALL_PROGRAM) $(ARCHIVE) $(DESTDIR)$(PREFIX)/$(LIB)/
	$(MKDIR)              $(DESTDIR)$(PREFIX)/include/
	$(INSTALL_DATA) $(HEADER) $(DESTDIR)$(PREFIX)/include/
	$(MKDIR)              $(DESTDIR)$(PREFIX)/bin/
	$(INSTALL_PROGRAM) $(UTIL) $(DESTDIR)$(PREFIX)/bin/
	$(MKDIR)              $(DESTDIR)$(PREFIX)/share/man/man1/
	$(INSTALL_DATA) $(MANFILE) $(DESTDIR)$(PREFIX)/share/man/man1/
ifeq ($(UNAME), Darwin)
	ln -s -f $(ARCHIVE) $(DESTDIR)$(PREFIX)/$(LIB)/$(THELIB).dylib
else
	ln -s -f $(ARCHIVE) $(DESTDIR)$(PREFIX)/$(LIB)/$(THELIB).so
	ln -s -f $(ARCHIVE) $(DESTDIR)$(PREFIX)/$(LIB)/$(THELIB).so.$(MAJOR)
	@if [ -z "$(DESTDIR)" ]; then echo "Run 'sudo ldconfig' to refresh the linker cache."; fi
endif

# The API man pages (section 3coda-c) are optional: 'make install-man'.
install-man:
	$(MAKE) -C man install DESTDIR="$(DESTDIR)" PREFIX="$(PREFIX)"

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/$(LIB)/$(ARCHIVE)
	rm -f $(DESTDIR)$(PREFIX)/$(LIB)/$(THELIB).dylib
	rm -f $(DESTDIR)$(PREFIX)/$(LIB)/$(THELIB).so $(DESTDIR)$(PREFIX)/$(LIB)/$(THELIB).so.$(MAJOR)
	rm -f $(DESTDIR)$(PREFIX)/include/$(HEADER)
	rm -f $(DESTDIR)$(PREFIX)/bin/$(UTIL)
	rm -f $(DESTDIR)$(PREFIX)/share/man/man1/$(MANFILE)
	$(MAKE) -C man uninstall DESTDIR="$(DESTDIR)" PREFIX="$(PREFIX)"

