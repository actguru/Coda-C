# Coda-C tests.  Run from this folder, or:  make -C test check
#
#   make check          build with AddressSanitizer + UBSan and run the regression suite
#   make check-known    also run the known-issue tests (open review findings, expected to fail)
#   make check-strict   like check, but any UBSan report fails the run
#   make clean          remove build/
#
# The tests compile ../coda-c.c directly so the sanitizers instrument the library itself.
# Use CC=clang (or gcc) to pick a compiler; the default is make's cc.

UNAME_S := $(shell uname -s)
IS_CLANG := $(findstring clang,$(shell $(CC) --version 2>/dev/null))

SAN     = -fsanitize=address,undefined -fno-omit-frame-pointer
# clang's UBSan "function" check rejects virtual calls (function pointers cast to another
# type). gcc does not know the flag, so add it for clang only (this includes Apple's cc).
ifneq ($(IS_CLANG),)
SAN    += -fno-sanitize=function
endif

LIBS    = -lm
# -ldl is a separate library on Linux; on macOS it is part of libSystem.
ifeq ($(UNAME_S),Linux)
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
check: $(BIN)
	@ASAN_OPTIONS=$(ASAN_LEAKS) UBSAN_OPTIONS=print_stacktrace=0 $(BIN) 2> $(UBLOG); rc=$$?; \
	n=$$(grep -c 'runtime error' $(UBLOG)); \
	if [ "$$n" -gt 0 ]; then echo "UBSan: $$n report(s) (full log: test/$(UBLOG))"; grep 'runtime error' $(UBLOG) | sort | uniq -c; fi; \
	grep -v 'runtime error' $(UBLOG) | grep -E 'ERROR|FAIL|SUMMARY' ; \
	exit $$rc

check-strict: $(BIN)
	@ASAN_OPTIONS=$(ASAN_LEAKS) UBSAN_OPTIONS=print_stacktrace=0:halt_on_error=1 $(BIN)

check-known: $(BIN)
	@CODA_KNOWN=1 UBSAN_OPTIONS=print_stacktrace=0 ASAN_OPTIONS=detect_leaks=0 $(BIN)

clean:
	rm -rf $(BUILD)

.PHONY: check check-strict check-known clean
