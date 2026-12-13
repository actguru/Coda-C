
# 🔱 Changes Logged Here 🔱

============================================================

## 4.3 (2026-12-13) CURRENT VERSION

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
