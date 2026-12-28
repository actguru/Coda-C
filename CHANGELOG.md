
# 🔱 Changes Logged Here 🔱

============================================================

## 4.5 (2026-12-28) CURRENT VERSION
 
### 🟢 Added

- `coda-h -info` prints information about the program as JSON: its name, version, build date, website and copyright.
- `CODA_C_RAW` is now made of bits, as in `coda-p.h`. 1 adds the short macros, as before, and 2 turns the new `sprintf` warning off. 3 does both.

### 🟡 Changed

- `coda-c.h` marks `sprintf` as deprecated on macOS, Linux and Windows. A program that calls it still works, with a compiler warning, but stops compiling with `-Werror`. Use `snprintf`, or define `CODA_C_RAW` with bit 2 set.
- The default dictionary hash is still FNV-1a with a final mix, but its multiplier is now picked by a seed that is chosen once per run, before `main`, from the time, the processor clock and two memory addresses. Keys prepared in advance to collide, for example in a file, no longer make a dictionary slow, except for some specially made keys of 512 or more characters; 16,384 of those, a 118 MB file, take about 6 seconds to load. The order of keys does not change, and neither does a hasher set with `Dictionary_hash()`. This is not cryptographic protection, see `docs/LIMITS.md`.
- An `Array` or `CArray` can hold 1,342,177,279 elements on 64-bit systems, up from 167,772,159. It still aborts when it has to grow past the limit.
- `Dictionary_subKey()` returns `NULL` for a `NULL` key. It crashed before.

### 🟢 Fixed

- `Dictionary_removeObject()` started again at the first key after each match, so removing an object stored under many keys was slow. It now goes through the dictionary once: removing 40,000 of 80,000 keys takes 4 ms instead of 2 seconds.
- `Keyword_Value()` and `Keyword_TakeItem()` did not count the keyword's own 8 bytes in their check for a word that is too long. Words of 16,777,207 to 16,777,214 characters are now stopped by that check, with its message.
- `coda-h` cut the argument list of an `OSig$` signature off at about 245 characters without a message. The limit is now the length of a source line, 1,022 characters.
- `coda-h` and the examples in the man pages no longer use `sprintf`.

### 🟢 Documentation

- `docs/LIMITS.md` has new sections on 32-bit systems and on `alocS`, which is used at your own risk, and lists the limits of `Array`, `Char_Value` and `Keyword`.
- Keys of a dictionary are not cleared by `Memory_SecurityOn`. The documentation now says so.

============================================================

## 4.4 (2026-12-23)
 
### 🔴 Breaking changes since 4.3

- `SubClassOk()` now requires subclass storage to be a multiple of `2*sizeof(void*)` instead of the pointer size. That is 16 bytes on 64-bit systems, the alignment `malloc` gives. On 32-bit systems it is 8, although some, such as gcc on 32-bit x86, need 16. A subclass that holds a single pointer, `huge` or `double` no longer compiles with it until an unused field is added. The object layout has not changed, so compiled programs are not affected.
- `AllKeys` is no longer a virtual function. `sig_AllKeys` is gone, so `obj_(AllKeys,dict)` does not compile, and a program built with 4.3 that uses it does not run with the 4.4 library. Call `Dictionary_AllKeysC()` instead.
- `coda-c.h` no longer defines `LINUX` and `APPLE`. Code that tests them still compiles, but skips those sections without a message. Test `__linux__` and `__APPLE__` instead. `coda-h` recognizes only the new names too, together with `_WIN32`, when it copies the platform check around a `//|` or `//>` line.

### 🟢 Added

- `Dictionary_AllKeysC()` returns the keys of a dictionary as a `NULL`-terminated array in plain memory, released with `cleanC` or `freeC`. The object size limit does not apply, so it works for any number of keys.
- `Char_Fmax()` formats like `Char_F()`, for results up to 16,777,214 characters, the longest string an object holds. `Char_F()` still cuts output off at 4,095.

### 🟢 Fixed

- `coda-h` copied a function parameter into a 128 byte buffer before checking its length, so a longer one overwrote the stack. Parameters up to 511 characters now work, and a longer one is an error.
- `make install` used `cp -a`, which left the installed files owned by the account that built them. It now uses `install`, so under `sudo` they belong to root. `INSTALL_PROGRAM` and `INSTALL_DATA` can be overridden; `INSTALL` is now the `install` command.
- `Memory_SecurityOn` did not clear freed objects when `coda-c.c` was compiled with gcc `-O2` without `-fPIC`: the compiler removed the `memset`.
- Releasing structures nested about 100,000 deep ran out of stack. Past 64 KB of stack, about 200 to 500 levels, objects now wait in an array that is emptied before the outermost `freeO()` returns.
- `Char_Value()`, `Keyword_Value()`, `Keyword_TakeItem()` and dictionary keys measured strings in `int`. A string over 4 GB wrapped to a small buffer, and the copy wrote past its end.
- `Dictionary_keywordFromWord()` did not compile in a program that included only `coda-c.h`. The header now includes `<stddef.h>`, which defines the `offsetof` it uses.
- Virtual calls aborted with "does not respond to" in programs built with gcc `-flto`, because the compiler made more than one copy of a signature's text and signatures are compared by address. The text is now a named constant with one address. Recompile code that defines signatures with the new `coda-c.h` to get the fix.
- `Dict_take()` on a `CDictionary` released the value it had just stored, which left a dangling pointer in the dictionary. A `CDictionary` now only stores the pointer, as `Array_take()` does on a `CArray`.
- `coda-h` did not check for write errors. On a full disk it replaced a good `coda_generated.H` with a cut-off one and reported "Updated". It now keeps the old files, removes its temporary ones and exits with an error.

### 🟡 Changed

- `make install` no longer installs the man pages for the library functions. `make install-man` installs them. `make uninstall` removes both.
- `Dictionary_AllKeys()` is deprecated in favor of `Dictionary_AllKeysC()`. It still works, with a compiler warning, and still aborts above 2,097,151 keys, which is now documented. To change a call, replace `cleanO` with `cleanC` (or `freeO` with `freeC`) and `Pointer_count(keys)` with `Dictionary_count(dict)`.
- The library versions that `coda-h` lists are now in the order they were registered, oldest first.
- macOS: the minimum version in the Makefile (`MACMIN`) is 10.8 again. It was 11.0 in 4.3.

### 🟢 Documentation

- New man pages and reference entries for `Dictionary_AllKeysC` and `Char_Fmax`. Man pages regenerated for 4.4.
- `README.md`, `USAGE.md` and `LIMITS.md` describe experimental Windows support: compile `coda-c.c` and `coda-c.h` into a program with MinGW-w64 gcc or clang.
- The class examples in the guides and man pages are padded to pass the new `SubClassOk()`.
- `LIMITS.md` describes how deeply nested structures are released, and what `ToContainer()` prints after an abort inside it is recovered with `longjmp`.
- `LIMITS.md` also covers plugins that define classes with the same name, and sizes too large for an `int` passed to `newOC()` or `alocO()`.
- `Array_Join()` is documented as being for plain `Char` objects and `Os()` constants only, not for `Char` subclasses with fields of their own.

### 🟢 Tests

- 104 tests in `test_coda`, up from 91. `make check` also runs new tests of `coda-h`, of virtual calls in a build with `-flto`, of `coda-c.h` included by itself, of the sizes `SubClassOk()` accepts and, on Linux, of the security wipe in an optimized build.

============================================================

## 4.3 (2026-12-13)

### 🟢 Fixed

- `Array_removeBlock()` checked its range with `dix+count`, which could overflow, so a call such as `Array_removeBlock(a,1,INT_MAX)` was accepted and over-read the heap or left a negative count. It now returns `false` for any range outside the array.
- `Array_takeBlock()` returns `false` when the new count would not fit in an `int`, and growing an array past the `int` range aborts with a message instead of overflowing.
- `Dictionary_removeObject()` used a freed entry when releasing the object ran a destructor that removed the next key. It now removes one match at a time and starts again after each one.
- `ToContainer()` measured its limit in stack bytes from the first call ever made on the thread, so calls from deeper in the stack returned `"?full?"`. It now limits nesting to 16 calls per thread. `Coda_stack_full()` and `Coda_stack_max` are removed.
- Arrays of 5 or fewer elements allocated new storage on every removal. They now keep their storage at the minimum capacity.
- macOS: the library's install name no longer includes `DESTDIR`, and the minimum macOS version is now 11.0 (`MACMIN`).
- `Array_Join()` added up the result size in `int`. Many elements with a long delimiter wrapped it to a small buffer, and the copy wrote past the end. Sizes are now added in 64 bits, and a result over the object size limit returns `NULL`.
- Destroying an `Array` or `Dictionary` used freed memory, or for a hashed dictionary aborted, when an element's destructor removed another element from the same container. Both destructors now detach their contents before releasing them.
- `ToContainer()` on a container that holds itself printed every repeat down to 16 levels, which aborts once the text passes 16 MB. A repeat of a container that is already being printed now shows `<cycle>`.
- The method-table hash added the probe step to a signed `int`, which could overflow (undefined behavior). It now uses unsigned arithmetic; every key lands in the same slot as before.

### 🟡 Changed

- The retain count stops at 65,535 instead of wrapping to 0. The object is still never freed, but `countO()` now reports 65,535.
- `Array_rawAddress()` and `Dictionary_AllKeys()` are marked `$FROZEN_ARRAY` and `$FROZEN_DICT` (empty macros). The address from `Array_rawAddress()` must not be passed back to `Array_insertBlock()` or `Array_takeBlock()` on the same array; this is documented, not checked.
- `Array_Join()` of an array with no `Char` elements returns the constant `""` (`Os("")`) instead of a new empty string. Release it with `freeO()` as before; do not write into it.

### 🟢 Documentation

- `Array_removeBlock`: a `count` of 0 at a valid index returns `true`, as the code has since 4.1.
- `Array_rawAddress`: do not insert from it into the same array.
- `LIMITS.md` describes the retain-count limit. Man pages regenerated for 4.3. `SECURITY.md` lists 4.3.x as supported.
- `Array`, `CArray`, `Dictionary` and `CDictionary` must not be subclassed (`API.md`, `LIMITS.md`, `OBJECT_MODEL.md`, man pages).
- The default dictionary hash has no seed: keys from untrusted input can be chosen to collide. Use `Dictionary_hash()` with a seeded hasher for those.
- A class must be quiet (no other thread calling or creating its objects) while methods are added to it. `Coda_C_Locker` does not cover method calls.
- A plugin must track methods it adds to classes it did not define and remove them with `codac_sig(Class_Host,sig,0)` before it is unloaded.
- Destructors run by `Global_objectsZero()` must not call `Global_objectAddress()`.
- `Array_Join()` returns `NULL` for a result over the object size limit; `ToContainer()` shows `<cycle>` and the overflow markers.

### 🟢 Tests

- 91 tests, up from 81: new regression tests for the fixes above, including `Array_Join` size overflow, container destructors that remove elements, and `ToContainer` cycles. `test_known_retain_count_wrap` now checks the saturating count.

============================================================

## 4.2 (2026-12-11)

### 🟢 Added

- `Class_instanceCount(&Isa_Class)` returns the number of live objects of a class, counting objects of its subclasses. Classless objects count under `Void`, and `NULL` means `Void`. The count lives in the class record, in the field that was `spare2`, so the layout of `CodaCLASS` on 64-bit platforms does not change.

- `Class_unregister(&Isa_Class)` removes a class so that its shared library can be unloaded. It refuses (and changes nothing) while objects of the class or a subclass are alive, or while a registered subclass exists. It frees the class's method table. `Signature_unregister(name)` removes a signature that no registered class still implements, and returns the same `CodaUnreg_*` codes (`CodaUnreg_Busy` while a class implements it, `CodaUnreg_NotFound` if it is unknown). See "Unloading a plugin" in `docs/OBJECT_MODEL.md`.

### 🟡 Changed

- `Memory_aloc()` is no longer declared in `coda-c.h`. Use `alocO()` and `newO()`.
- `Memory_reclass()` returns `NULL` for a `NULL` or `Os()` object instead of aborting. It moves the instance count from the old class to the new one, including the classes below a transparent class.

### 🟢 Documentation

- New man pages and reference entries for `Class_instanceCount`, `Class_unregister`, `Signature_unregister` and `Memory_reclass`.
- New "Unloading a plugin" section in `docs/OBJECT_MODEL.md`, with a working example. `LIMITS.md` and `API.md` now describe how to unload a library that defined classes, in place of "never unload".

## 4.1 (2026-12-08)
 
### 🔴 Breaking changes since 4.0

- The short macros `$`, `_`, `_$` and `ei` are now off by default, so they cannot clash with your own code. Define `CODA_C_RAW` before including `coda-c.h` to use them. (`CODA_BASIC` no longer exists.)
- `Array_addObject()` (`Array_add()`) and `Array_removeAll()` now return `void`, matching their virtual signatures. Code that used the old `bool` result must check `Array_count()` instead.
- `Class_dictionary()`, `Signature_dictionary()` and `Version_dictionary()` are renamed `Class_dictionary_unlocked()`, `Signature_dictionary_unlocked()` and `Version_dictionary_unlocked()`. The names say that the call does not use the new lock hook.
- `Array_removeBlock(array,index,0)` returns `true` for any valid index, and `false` for an invalid index or a negative count.

### 🟢 Fixed

- Virtual calls to `addObject` and `removeAll` went through a function pointer whose return type did not match the function. That is undefined behavior, and the returned value could contain stray bits. The signatures now match.
- `keepO()` and `freeO()` update the retain count with a compare-and-swap loop. The old check-then-update could race at the 0 and 65,535 boundaries, where a count of 0 means "never freed".
- `coda-h` reports `malformed OSig()` and `malformed OSig$()` instead of silently skipping a bad signature.

### 🟢 Added

- Optional thread locking for the class, signature and version registries: set `Coda_C_Locker` to a function that locks and unlocks your own mutex. It is `0` by default, so there is no locking and no cost. It makes loading plugins and registering classes from several threads safe. It covers registration only; `Global_objectsZero()` takes no lock and is for the end of the program, after every other thread has exited.
- Tests: 79, up from 76. New tests cover the `void` returns through the virtual interface, zero-count `Array_removeBlock`, and the lock hook.

### 🟢 Documentation

- The guides, `REFERENCE.md` and the man pages describe `CODA_C_RAW`, the `void` returns, the `_unlocked` registry functions, `Coda_C_Locker`, and loading plugins from several threads.
- `SECURITY.md` lists 4.1.x as the supported series.

============================================================

## 4.0 (2026-12-04)
 
### 🟢 Replace: Coda-C_MAN.pdf with man pages

============================================================

## 3.7 (2026-12-02)
 
### 🟢 Add folders: docs, man

============================================================

## 3.6 (2026-11-26)
 
### 🟢 Tests, improved hashing

============================================================

## 3.5 (2026-11-24)
 
### 🟢 Hardening

============================================================

## 3.4 (2026-11-22)
 
### 🟢 Alignment fixes, Dictionary Hash

============================================================

## 3.3 (2026-10-05)
 
### 🟢 Diagnostic level limit

============================================================

## 3.2 (2026-10-01)
 
### 🟢 Simplified builtin Class functions

============================================================

## 3.1 (2026-09-25)
 
### 🟢 Allow Zero Count Objects

============================================================

## 3.0 (2026-09-01)
 
### 🟢 Initial Release
