#!/bin/sh
# SubClassOk() must accept and reject the right storage sizes.  Run by:  make check
# Usage: test_subclassok.sh <compiler>       (sizes are for 64-bit systems)
fail=0
compiles() {
	printf '%s\n' '#include "../coda-c.h"' 'struct Sub_ { char data['$1']; };' '#define class Sub' 'CodaClassZerosC();' \
		'CodaClass(Sub,struct Sub_,Root);' 'SubClassOk();' '#undef class' | $CC -std=gnu17 -I. -fsyntax-only -x c - 2>/dev/null
	}
check() {
	compiles $1; got=$?; [ $got = 0 ] || got=1
	if [ $got = $2 ]; then echo "ok       subclassok_$1_bytes_$3"; else echo "not ok   subclassok_$1_bytes_$3"; fail=1; fi
	}
CC=$1
check 16 0 accepted
check 48 0 accepted
check 1  1 rejected
check 8  1 rejected
check 24 1 rejected
exit $fail
