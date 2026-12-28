# Coda-C tests.  Run from this folder, or:  make -C test check
#
#   make check          build with AddressSanitizer + UBSan and run the regression suite
#   make check-known    also run the known-issue tests (open review findings, expected to fail)
#   make check-strict   like check, but any UBSan report fails the run
#   make clean          remove build/
#
# The tests compile ../coda-c.c directly so the sanitizers instrument the library itself.
# Use CC=clang (or gcc) to pick a compiler; the default is make's cc.
#
# On Windows, run it in an MSYS2 shell: UCRT64 with CC=gcc, or CLANG64 with CC=clang.

UNAME_S := $(shell uname -s)
IS_CLANG := $(findstring clang,$(shell $(CC) --version 2>/dev/null))

# yes when the compiler makes Windows programs (MinGW-w64)
WINDOWS  := $(if $(findstring -w64-,$(shell $(CC) -dumpmachine 2>/dev/null)),yes)

ifeq ($(WINDOWS),)
SAN     = -fsanitize=address,undefined -fno-omit-frame-pointer
else ifneq ($(IS_CLANG),)
SAN     = -fsanitize=undefined
else
# MinGW-w64 gcc has no sanitizer libraries, so undefined behavior stops the program without a report.
SAN     = -fsanitize=undefined -fsanitize-trap=undefined
endif
# clang's UBSan "function" check rejects virtual calls (function pointers cast to another
# type). gcc does not know the flag, so add it for clang only (this includes Apple's cc).
ifneq ($(IS_CLANG),)
SAN    += -fno-sanitize=function
endif

LIBS    = -lm
# -ldl is a separate library on Linux; on macOS it is part of libSystem.
ifeq ($(UNAME_S)$(WINDOWS),Linux)
LIBS   += -ldl
endif

# LeakSanitizer is not available on macOS. Every test already checks Object_Counter, so a
# leaked object still fails the test that leaked it.
ifeq ($(UNAME_S),Darwin)
ASAN_LEAKS = detect_leaks=0
else
ASAN_LEAKS = detect_leaks=1
endif

CFLAGS  = -std=gnu17 -g -O1 -Wall -Wextra $(SAN) -I..
BUILD   = build
BIN     = $(BUILD)/test_coda
UBLOG   = $(BUILD)/ubsan.log

$(BIN): test_coda.c ../coda-c.c ../coda-c.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) test_coda.c ../coda-c.c -o $(BIN) $(LIBS)

# UBSan reports go to a log and are summarised after the run. `check` does not fail on them
# (use check-strict for that), but the library is currently clean.
check: $(BIN) check-coda-h check-wipe check-seed check-lto check-subclassok check-header
	@ASAN_OPTIONS=$(ASAN_LEAKS) UBSAN_OPTIONS=print_stacktrace=0 $(BIN) 2> $(UBLOG); rc=$$?; \
	n=$$(grep -c 'runtime error' $(UBLOG)); \
	if [ "$$n" -gt 0 ]; then echo "UBSan: $$n report(s) (full log: test/$(UBLOG))"; grep 'runtime error' $(UBLOG) | sort | uniq -c; fi; \
	grep -v 'runtime error' $(UBLOG) | grep -E 'ERROR|FAIL|SUMMARY' ; \
	exit $$rc

# The header generator, with the same sanitizers.
GEN     = $(BUILD)/coda-h
$(GEN): ../coda-h.c ../coda-c.c ../coda-c.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) ../coda-h.c ../coda-c.c -o $(GEN) $(LIBS)

check-coda-h: $(GEN) test_coda_h.sh
	@ASAN_OPTIONS=detect_leaks=0 sh ./test_coda_h.sh "$(CURDIR)/$(GEN)" $(WINDOWS)

# Optimized and without sanitizers, see test_wipe.c. --wrap needs GNU ld or lld, so not on macOS.
WIPE    = $(BUILD)/test_wipe
$(WIPE): test_wipe.c ../coda-c.c ../coda-c.h
	@mkdir -p $(BUILD)
	$(CC) -std=gnu17 -O2 -Wall -Wextra test_wipe.c ../coda-c.c -o $(WIPE) -Wl,--wrap=free $(LIBS)

ifneq ($(UNAME_S),Darwin)
check-wipe: $(WIPE)
	@$(WIPE)
else
check-wipe:
	@echo "skipped  test_security_wipe_survives_optimizer (not on macOS)"
endif

# Link-time optimization, see test_lto.c. gcc is told to split the program as far as it can, because
# that is when it makes copies of constants.
LTO     = $(BUILD)/test_lto
LTOFLAGS = -flto
ifeq ($(IS_CLANG),)
LTOFLAGS += -flto-partition=max
endif
$(LTO): test_lto.c ../coda-c.c ../coda-c.h
	@mkdir -p $(BUILD)
	$(CC) -std=gnu17 -O2 -Wall -Wextra $(LTOFLAGS) -I.. test_lto.c ../coda-c.c -o $(LTO) $(LIBS)

check-lto: $(LTO)
	@$(LTO)

# The seed of the dictionary hash, see test_seed.c. It includes ../coda-c.c itself.
SEED    = $(BUILD)/test_seed
$(SEED): test_seed.c ../coda-c.c ../coda-c.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) test_seed.c -o $(SEED) $(LIBS)

check-seed: $(SEED)
	@ASAN_OPTIONS=$(ASAN_LEAKS) $(SEED)

# A program that includes only coda-c.h
check-header: ../coda-c.h test_header.c test_sprintf.sh
	@$(CC) -std=gnu17 -Wall -Wextra -Werror -fsyntax-only test_header.c && echo "ok       header_alone"
	@sh ./test_sprintf.sh "$(CC)"

check-subclassok: ../coda-c.h test_subclassok.sh
	@sh ./test_subclassok.sh "$(CC)"

check-strict: $(BIN)
	@ASAN_OPTIONS=$(ASAN_LEAKS) UBSAN_OPTIONS=print_stacktrace=0:halt_on_error=1 $(BIN)

check-known: $(BIN)
	@CODA_KNOWN=1 UBSAN_OPTIONS=print_stacktrace=0 ASAN_OPTIONS=detect_leaks=0 $(BIN)

clean:
	rm -rf $(BUILD)

.PHONY: check check-coda-h check-wipe check-seed check-lto check-subclassok check-header check-strict check-known clean
