# Coda-C
Object Oriented Programming in C
[![tests](https://github.com/actguru/Coda-C/actions/workflows/test.yml/badge.svg)](https://github.com/actguru/Coda-C/actions/workflows/test.yml)
## ⭐️ The Coda-C Library ⭐️

This library provides the tools to write OOP directly in C, without any pre-processing.
A command line tool for header generation, `coda-h`, is included.

```c
#include <coda-c.h>

int main() {
	cleanO Array names=newO(Array);          // freed automatically at end of scope
	Array_take(names,Char_Value("Ada"));     // the array owns the new string
	Array_add(names,Os("Linus"));            // a string constant, nothing to free
	printf("%d names, first is %s\n",Array_count(names),(char *)Array_sub(names,0));
	}
```

## 🟡 What makes it different

I don't know of another C library that puts these together:

* Objects that are also plain C data, so a `Char` works with `printf` and `strlen`
* A new method is declared on its own. Any class can add it, and only the classes that have it mention it
* Ownership you can read in the names, such as `Array_take` and `Array_add`
* Cleanup at the end of a scope with `cleanO`
* Short classes in ordinary gcc or clang, with no preprocessor of its own

## 🔵 Features:

* Retain counted objects
* Dynamic Array and Dictionary
* Virtual functions obj_ & super_
* String constant objects Os("string")
* Subclasses keep working when a base class grows, with no recompiling
* Header Generator included: $ coda-h

## 📖 Documentation

* [docs/](docs/README.md): usage guide, API reference, object model, limits, testing, examples
* Man pages: `man coda-h` after installing, and `man 3coda-c Array_Join` after `make install-man`
* PDF guide: `Coda-C.pdf`, an older guide written for version 3.0. Where it differs, follow the documents in `docs/`.

## 🟤 Requirements

* gcc or clang supporting `-std=gnu17`

## 🟢 Building

`make` builds the library and `coda-h`. `make install` installs them, the header and the `coda-h` man page under `PREFIX`: /usr/local on macOS, /usr on Linux. Override it with, for example, `make install PREFIX=/usr/local`.

The man pages for the library functions are not installed by default. `make install-man` adds them, with the same `PREFIX`. `make uninstall` removes both.

On Linux:

* Run `sudo ldconfig` after `sudo make install` to refresh the linker cache.
* On distributions that keep 64-bit libraries in `lib64`, add `LIB=lib64` (for example `sudo make install LIB=lib64`).
* If you install under `/usr/local`, make sure `/usr/local/lib` is in the linker's search path (`/etc/ld.so.conf.d/`).

`make test` runs the test suite under the address and undefined-behavior sanitizers.

Windows support is experimental. Add `coda-c.c` and `coda-c.h` to your project and build with MinGW-w64 gcc or clang. See [USAGE.md](docs/USAGE.md#1-build-and-install).

## 🟣 Examples

After installing the library, compile the programs in `examples/` with `cc -std=gnu17 FILE.c -lcoda-c`. The library links the math library itself, so `-lcoda-c` is enough. A program that calls `dlopen` needs `-ldl` on glibc before 2.34.

To try the library without installing it, compile from the build folder after `make`:

```
cc -std=gnu17 -I. examples/shapes.c -L. -lcoda-c -Wl,-rpath,"$PWD" -o shapes
```

## ⚠️  Limits

* Objects are limited to 16 MB (16,777,215 bytes)
* Retain counts are limited to 65,535; past that an object is never freed (it leaks, it does not crash)
* Plain C strings are not objects, use Os("string") instead
* Most misuse aborts with a message. A bad array index returns `false`.
* Not thread-safe by default. Retain and release are atomic, but arrays and dictionaries have no locks. The class, signature and version registries have an optional lock hook, `Coda_C_Locker`, for loading plugins from several threads (see [docs/LIMITS.md](docs/LIMITS.md#threads))

## License

AGPL-3.0-or-later. See `LICENSE`.
