#!/bin/sh
# Build and run the plugin unload example. Run from this folder; CODA is the Coda-C source folder.
# './build.sh clean' removes what it built.
[ "$1" = clean ] && exec rm -rf libcoda-c.so libbase.so plugin.so host *.dSYM
CODA=${CODA:-..}
F="-std=gnu17 -g -I$CODA"
cc $F -fPIC -shared $CODA/coda-c.c -o libcoda-c.so -lm -pthread &&
cc $F -fPIC -shared base.c   -o libbase.so -L. -lcoda-c &&
cc $F -fPIC -shared plugin.c -o plugin.so  -L. -lbase -lcoda-c &&
cc $F host.c -o host -L. -lbase -lcoda-c -ldl &&
LD_LIBRARY_PATH=. ./host
