#!/bin/sh
# coda-c.h marks sprintf as deprecated unless bit 2 of CODA_C_RAW is set, and bit 1 adds the short macros.
# Run by:  make check    Usage: test_sprintf.sh <compiler>
CC=$1; fail=0
check() { # <name> <expected: 0 compiles, 1 is an error> <flags> <code>
	printf '%s\n' '#include "../coda-c.h"' "$4" | $CC -std=gnu17 $3 -Werror=deprecated-declarations -I. -fsyntax-only -x c - 2>/dev/null; got=$?
	[ $got = 0 ] || got=1
	if [ $got = $2 ]; then echo "ok       $1"; else echo "not ok   $1"; fail=1; fi
	}
CALL='void f(char *buf) { sprintf(buf,"%d",1); }'
SHORT='int g(int a) { if (a) return 1; ei (a==0) return 2; return 3; }'
check sprintf_deprecated           1 ""               "$CALL"
check sprintf_deprecated_optimized 1 "-O2"            "$CALL"
check sprintf_deprecated_raw_1     1 "-DCODA_C_RAW=1" "$CALL"
check sprintf_allowed_raw_2        0 "-DCODA_C_RAW=2" "$CALL"
check sprintf_allowed_raw_3        0 "-DCODA_C_RAW=3" "$CALL"
check short_macros_off             1 ""               "$SHORT"
check short_macros_off_raw_2       1 "-DCODA_C_RAW=2" "$SHORT"
check short_macros_raw_1           0 "-DCODA_C_RAW=1" "$SHORT"
check short_macros_raw_3           0 "-DCODA_C_RAW=3" "$SHORT"
exit $fail
