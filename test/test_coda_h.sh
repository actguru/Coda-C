#!/bin/sh
# Tests for the header generator.  Run by:  make check    Usage: test_coda_h.sh <coda-h program> [yes, on Windows]
GEN=$1; WINDOWS=$2; DIR=$(mktemp -d) || exit 1
trap 'rm -rf "$DIR"' EXIT
fail=0
report() { if [ "$2" = 0 ]; then echo "ok       $1"; else echo "not ok   $1"; fail=1; fi; }

# param <n>: a source file with one function whose parameter is exactly n characters
param() { awk -v n="$1" 'BEGIN { s="int "; while (length(s)<n) s=s "x"; print "int f(" s ",int y) {\n\treturn y;\n\t}" }' > "$DIR/a.c"; }
gen() {
	rm -f "$DIR"/*.H; sh -c 'cd "$1" && "$2" -f -q; exit $?' sh "$DIR" "$GEN" > "$DIR/log" 2>&1; rc=$?
	[ -e "$DIR/coda_generated.H" ] && unix_lines "$DIR/coda_generated.H"
	return $rc
	}
unix_lines() { tr -d '\r' < "$1" > "$DIR/lines" && cat "$DIR/lines" > "$1"; }      # Windows ends lines with \r\n

for n in 120 127 128 166 511; do
	param $n; gen && grep -q "^int f(int x*,int y);" "$DIR/coda_generated.H"
	report "coda_h_parameter_$n" $?
done
param 512; gen; grep -q "function parameter too long" "$DIR/log"
report coda_h_parameter_512_is_an_error $?

# A platform check around a //| line must reach the header unchanged
printf '%s\n' '#if __APPLE__' '//| int on_apple(void);' '#elif __linux__' '//| int on_linux(void);' '#endif' \
	'#if !_WIN32' '//| int not_windows(void);' '#endif' > "$DIR/a.c"
gen
guard() { grep -A1 "^#if $1\$" "$DIR/coda_generated.H" 2>/dev/null | grep -q "$2"; report "coda_h_platform_$2" $?; }
guard __APPLE__ on_apple
guard __linux__ on_linux
guard '!_WIN32' not_windows

# A long argument list of a signature
awk 'BEGIN { s="typedef void OSig$(longsig"; for(j=0;j<12;++j) { a=",int argument_" j "_"; while (length(a)<78) a=a "x"; s=s a }; print s ",int last);" }' > "$DIR/a.c"
gen && grep -q "^	typedef void OSig(longsig)(Obj,int argument_0_x*,.*,int argument_11_x*,int last);" "$DIR/coda_generated.H"
report coda_h_long_signature $?

# -info prints one JSON object of strings and writes no files
mkdir "$DIR/empty"
sh -c 'cd "$1" && "$2" -info' sh "$DIR/empty" "$GEN" > "$DIR/info"; rc=$?; unix_lines "$DIR/info"
[ $rc = 0 ] && [ -z "$(ls "$DIR/empty")" ] && awk '
	NR==1 { if ($0!="{") bad=1; next }
	/^ *}$/ { if (comma) bad=1; closed=NR; next }
	{ if (closed || (NR>2 && !comma) || $0 !~ /^ *"[A-Za-z]+" : "[^"]*",?$/) bad=1; comma=($0 ~ /,$/) }
	END { exit !(!bad && closed==NR && NR>2) }' "$DIR/info"
report coda_h_info_is_json $?
ver=$(sed -n 's/.*define QVersion[^"]*"\([^"]*\)".*/\1/p' ../coda-h.c)
[ -n "$ver" ] && grep -q "\"Version\" : \"$ver\"" "$DIR/info"
report coda_h_info_version $?

# When the header can't be written completely, the old one must stay. A file size limit stands in for a full disk.
# Windows has no such limit.
[ -n "$WINDOWS" ] && { echo "skipped  coda_h_failed_write_keeps_old_header (not on Windows)"; exit $fail; }
echo 'int first(int a) { return a; }' > "$DIR/a.c"; gen; cp "$DIR/coda_generated.H" "$DIR/old"
awk 'BEGIN { for(j=0;j<1000;++j) print "int function_number_" j "(int a,int b) { return a+b; }" }' > "$DIR/a.c"
sh -c 'trap "" XFSZ; ulimit -f 16; cd "$1" && "$2" -f -q; exit $?' sh "$DIR" "$GEN" > "$DIR/log" 2>&1
[ $? != 0 ] && cmp -s "$DIR/coda_generated.H" "$DIR/old" && grep -q "can't write" "$DIR/log" && [ ! -e "$DIR/_temp_generated.H-" ]
report coda_h_failed_write_keeps_old_header $?
exit $fail
