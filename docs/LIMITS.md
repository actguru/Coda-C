# Limits, behavior to know, and known issues

What Coda-C 4.5 will and will not do, with the numbers that were measured. The [Known issues](#known-issues) section describes the library as of this version and may be out of date after later releases.

## Summary

| Area | Limit or rule |
| --- | --- |
| Single object size | Up to 16,777,215 bytes (24 bits), for `newO`, `newOC` and `alocO` alike. `Memory_alocO_max()` returns the limit |
| Subclass storage | The parts of a subclass object in front of its root class total under 65,520 bytes, headers included |
| Retain count | 65,535 at most, then it stays there and the object is never freed |
| `Char_F` result | 4,095 characters, longer output is cut off |
| `Char_Fmax` result | 16,777,214 characters, longer output is cut off |
| `Char_Value` string | 16,777,214 characters, it aborts above that |
| `Keyword` word | 16,777,206 characters on 64-bit systems. `Keyword_Value` and `Keyword_TakeItem` abort above that |
| `Array` / `CArray` size | 1,342,177,279 elements on 64-bit systems. It aborts when it has to grow past that. Not limited by the object size limit |
| `Dictionary` size | Not limited by the object size limit |
| `Dictionary_AllKeysC` | Not limited by the object size limit |
| `Dictionary_AllKeys` (deprecated) | At most 2,097,151 keys, because the list is one object. It aborts above that |
| Strings passed as objects | Must be `Char` objects or `Os()` constants |
| Subclassing containers | `Array`, `CArray`, `Dictionary` and `CDictionary` must not be subclassed |
| Compiler | gcc or clang with `-std=gnu17` |
| Threads | Objects and containers are not synchronized |
| Dictionary hash | Seeded in each run, so ordinary keys prepared to collide do not. Not cryptographic: some keys of 512 or more characters still can, at about 118 MB for a 6 second delay. A server open to strangers should use `Dictionary_hash()` with its own hasher |

## Plain C strings are not objects

`Obj` is `void *`, so the compiler will not stop you from passing a plain `char *` where an object is expected. Do not. Every object function reads two bytes in front of the pointer to tell objects from constants, and a plain string has something else there. The result is undefined behavior.

| You have | Do this |
| --- | --- |
| A string literal | `Os("literal")` |
| A `char *` you want to keep | `Char_Value(s)` |
| A `char *` you only want to use briefly | Use it as a `char *`. It becomes a problem only when you hand it to an object function. |

Going the other way is always fine: any `Char` or `Os` constant is a valid `char *`.

`Os` takes a string literal, not a variable. Do not write to an `Os` constant.

## Containers cannot be subclassed

`Array`, `CArray`, `Dictionary` and `CDictionary` must not be subclassed, either transparently (`CodaClassTransC()`) or with storage of their own. A transparent subclass replaces the class record in the container's header, and the container retains and releases its elements through that record's `ekeep` and `etor` hooks, which `CodaClassTransC()` sets to 0: elements are not retained, and the container keeps dangling pointers once their owners release them. A subclass with storage puts its own part in front of the container's, so `Array_` and `Dictionary_` functions given the object reach the wrong part. To add behavior, wrap the container in a class of your own that holds it as a field. Nothing checks this at compile or run time.

## Object size

An object's storage is limited by the 24-bit `size` field in its header: 16,777,215 bytes. `newO`, `newOC`, the class constructors and `alocO` all abort for anything larger, and `Memory_alocO_max()` returns the limit so a program can check first. The size is an `int`, so a larger `size_t` can wrap before the check sees it: 4 GB + 16 becomes 16. Compare a size that comes from outside your program with `Memory_alocO_max()` first. Measured on 4.2:

| Call | Result |
| --- | --- |
| `newOC(Char,9000000)` | works, size 9,000,000 |
| `newOC(Char,16777215)` | works, size 16,777,215 |
| `newOC(Char,16777216)` | aborts: `Memory_newOOR: Char: 16777216 x 1 bytes is too large for one object` |
| `alocO(16777215)` | works, size 16,777,215 |
| `alocO(16777216)` | aborts: `Memory_aloc: object size 16777216 range (0..16777215)` |
| `alocO(20000000)` | aborts |

Versions before 3.7 accepted `alocO(20000000)` and reported a size of 3,222,784, because the size wrapped at 16,777,216. Builds before the 3.7 update stopped `newO` and `newOC` at 8,388,607 bytes.

The limit is per object. An `Array` keeps its elements in separate memory, so it can hold millions of elements: arrays of 2,000,000 elements were created and cleared in testing. The limit matters for one large `Char`, `Pointer` or `kize` object, or for a memory block made with `alocO`. For larger blocks use `allocC`, which has no such limit and returns plain memory that is not an object.

An `Array` or `CArray` has its own limit. On 64-bit systems it aborts with `CArray_Upgrade: array too large` when it has to grow to hold more than 1,342,177,279 elements. The pointers alone take about 17 GB at that size, so memory usually runs out first, which also aborts. On 32-bit systems memory always runs out first. The add, take and insert functions all abort, so the ones that return `bool` do not return `false` for this. An array filled one element at a time may get somewhat further, because it grows ahead of what it needs. Do not rely on that: check `Array_count` first if an array can get this large.

### Subclass storage

A subclass object keeps the storage of every subclass part in front of its root class, and each part has its own 16-byte header. The distance from the object back to the start of the allocation is stored in 16 bits, so these parts together, headers included, must stay under 65,520 bytes. A subclass with a 65,000 byte field works. One of 65,504 bytes aborts with `Memory_aloc: subclass storage 65520 too large (limit 65519)`. The root class is not counted, so it can be as large as a plain object.

## Retain counts

The retain count is 16 bits. Counting from 1, the 65,534th `keepO` call takes it to 65,535, the maximum, and it stays there. An object at the maximum is never freed: `keepO` and `freeO` leave the count alone and the object leaks. There is no warning. `countO` reports 65,535. Before 4.3 the count wrapped to 0, which also meant "never freed".

If one object may be shared by more than 65,534 owners, give each group its own object or keep your own counter.

## Clearing freed memory

`Memory_SecurityOn` (on by default) overwrites an object with zeros when it is destroyed. It does not cover dictionary keys: a `Dictionary` or `CDictionary` copies each key into plain memory, and that copy is freed without being cleared, so its text can stay in memory. The same is true of any other memory from `allocC`. Do not use a password or other secret as a key. Store it as a value, in a `Char` object, which is cleared.

## Deep structures

Releasing an object can release others inside it, level by level, one call inside the next. When those calls have used 64 KB of stack, about 200 to 500 levels depending on the compiler and its options, deeper objects wait in an array and are destroyed before the outermost `freeO` returns. A structure of any depth can be freed without running out of stack. Only a destructor that far down can notice the difference: an object it releases may be destroyed a little later.

If `Die_hook` leaves a destructor with `longjmp`, objects that are waiting are destroyed by a later `freeO`. A `freeO` called more than 64 KB further down the stack than the interrupted one may also leave its object for a later call.

## Errors abort the program

Coda-C reports misuse by aborting, not by returning an error code:

| Situation | Result |
| --- | --- |
| `newOC(class,0)` for a class without `CodaClass_Zerok()` | aborts |
| `obj_` with a signature the object does not implement | aborts, `does not respond to` |
| `newO`/`newOC` for an object over the size limit | aborts |
| `Assert_` failing | aborts |
| Out of memory in `allocC` | aborts |
| `Dictionary_AllKeys` on more than 2,097,151 keys | aborts |
| `Array` or `CArray` growing past 1,342,177,279 elements | aborts, `array too large` |

These are gentler:

| Situation | Result |
| --- | --- |
| `Array_sub` past either end | `NULL` |
| `Array_insertAt`, `Array_replaceAt`, `Array_removeAt`, `Array_removeBlock`, `Array_insertBlock`, `Array_takeBlock` with an invalid index | `false`, nothing changes and nothing is retained |
| `Array_removeLast` on an empty array | `false` |
| `Array_removeAll` on an empty array | no effect |
| `Dict_sub` for a missing key | `NULL` |
| `Dictionary_removeKey` for a missing key | `false` |
| `freeO(NULL)`, `keepO(NULL)` | no effect |
| `Array_count(NULL)`, `Dictionary_count(NULL)` | `0` |
| `Array_Join` result over the object size limit | `NULL`; `ToContainer` shows `?ToContainer-Overflow?` |

`Die_` and `Assert_` abort, so the process ends with `SIGABRT`. `Quit_` exits with status -1 (255). `Die_hook` and `Msg_hook` let you capture the message. After the hook returns the program still ends, unless the hook itself jumps away, as in the next section.

`Assert_` is always on. Building with `-DNDEBUG` does not remove it.

### Recovering from an abort

Coda-C has no built-in way to catch an abort. A program that must keep running, such as a server or a plugin host, can set `Die_hook` to a function that jumps back to a point it chose. Do this only to log, clean up what you own and stop or restart the unit of work. After an abort the data the failing call was using may be half-updated.

```c
#include <coda-c.h>
#include <setjmp.h>

static jmp_buf recover;
static Char reason;

static void jump_back(Char msg,int trace) {
	(void)trace;
	reason=msg;                 // we never return, so Die_Object will not free it: it is ours now
	longjmp(recover,1);
	}

int main() {
	Die_hook=jump_back;
	if (setjmp(recover)==0) {
		alocO(-1);              // an error that normally aborts
		puts("not reached");
		}
	else {
		printf("caught: %s\n",reason);
		freeO(reason);
		}
	Die_hook=0;                 // back to the normal abort
	}
```

Output:

```text
caught: Die:Memory_aloc: object size -1 range (0..16777215) class: ?ZERO?
```

Things to know:

- The hook receives the message as a `Char` that `Die_Object` frees after the hook returns. When the hook jumps away it must take the message, as above, or free it, or it leaks.
- Set `Die_hook` back to `NULL` when you are done, or the next error jumps to a stale `jmp_buf`.
- The hook is one global variable. With threads, give each thread its own recovery point and do not let two threads set it at once.
- `longjmp` does not run `cleanO` cleanups (next section), so objects created between the `setjmp` and the failure leak.
- `ToContainer()`, a diagnostic function, does not forget the containers it was printing when the jump leaves it, for example from an abort in a class's own `ToString`. In that thread, those containers then print as `<cycle>`, and once 16 have been left behind everything prints as `?full?`. Only the text is affected, not the containers.

## When `cleanO` runs

`cleanO` and `cleanC` use the GCC and Clang `cleanup` attribute. How the scope is left decides whether the object is released:

| How the scope is left | Object released |
| --- | --- |
| Reaching the closing brace, `return`, `break`, `continue`, `goto` out of the scope | yes |
| `pthread_exit()` or `pthread_cancel()` in the thread | only if the code was compiled with `-fexceptions` |
| A C++ exception passing through the frame | only if the code was compiled with `-fexceptions` |
| `longjmp()`, including a jump out of `Die_hook` | no |
| `exit()`, `abort()`, `Die_`, `Quit_`, `Assert_` | no |

Some systems add `-fexceptions` to their default compiler flags, so the same code can behave differently when built elsewhere. If a thread can be cancelled while it is inside a Coda-C call, the unwinding can release locals while a container is half-updated, so do not cancel such threads. Block cancellation around Coda-C calls with `pthread_setcancelstate()`.

## Strings

- `Char_F` formats into a 4,095 character buffer and cuts longer output off without an error. Use `Char_Fmax` for text that may be longer.
- `Char_Fmax` cuts output off at 16,777,214 characters, the longest string an object holds, without an error. Output over 4,095 characters is formatted twice, so the arguments must not change in between. If `vsnprintf` reports an error, such as a wide character it cannot convert or more than 2 GB of output, you get at most 4,095 characters of what it wrote, which can be an empty string.
- `Msg_`, `Log_`, `Quit_` and `Die_` build their message with `Char_F`, so it is cut off at 4,095 characters.
- `Char_NewBlock` copies exactly the bytes you give it and does not add a terminator.
- `Array_Join` considers only `Char` elements and silently skips the rest. Use it only with plain `Char` objects and `Os()` constants. A `Char` subclass with its own fields is not skipped, and its fields are read as text.

## Stack memory with `alocS`

`alocS` takes memory from the stack with `alloca`. Its use is generally discouraged, so use it at your own risk:

- There is no error when the stack runs out. The program normally crashes. `allocC` aborts with a message instead.
- The memory is freed when the function returns, not at the end of a block. In a loop it adds up: on Linux, 100,000 calls of 1,000 bytes in one function crashed with the usual 8 MB stack.
- Do not return the pointer or store it anywhere that outlives the function, and do not pass it to `freeC` or `cleanC`.
- `alloca` is not part of standard C. A program that uses `alocS` needs `-std=gnu17`; it does not build with `-std=c17` on Linux.

Use it only for a small, fixed size, never in a loop and never for a size that comes from input. Otherwise use `allocC` with `cleanC`, which frees the memory at the end of the scope:

```c
cleanC Char buf=allocC(size); // Char, not char *: cleanC makes the variable const
```

## Threads

The retain count and `Object_Counter` are atomic, and `keepO` and `freeO` update the count with a compare-and-swap loop. That makes retaining and releasing safe, but only for an object the caller already holds a reference to: retaining an object while another thread releases its last reference is still a race. `Array` and `Dictionary` have no locks. Treat objects as belonging to one thread at a time, or add your own locking around shared ones.

The class, signature and version registries have an optional lock hook, `Coda_C_Locker`, which is `0` by default. Set it to a function that locks and unlocks your own mutex and the registration functions call it, so plugins can be loaded or classes registered from several threads. Classes that register in constructors before `main` need no lock, because nothing else is running yet. The hook covers registration only: `Class_dictionary_unlocked()` and its relatives hand back the raw dictionary, and `Global_objectAddress()` uses the same hook. `Global_objectsZero()` takes no lock: it is for the end of the program, to let a leak checker see a balanced `Object_Counter`, so call it only after every other thread has exited. The destructors it runs must not call `Global_objectAddress()`, because recording a global during the walk can move the list being walked (undefined behavior) and that global is not released.

## Plugins

Classes in a shared library loaded with `dlopen` register themselves and work like any other class (see [OBJECT_MODEL.md](OBJECT_MODEL.md#loading-classes-from-a-plugin)). Do not `dlclose` a library that defined a class or signature until it has called `Class_unregister()` and `Signature_unregister()` (see [Unloading a plugin](OBJECT_MODEL.md#unloading-a-plugin)). The registries keep pointers into it, and the next use crashes. Free all objects of such a class first, and keep the library loaded until the process ends. `Class_instanceCount(&Isa_Name)` tells you whether any objects of a class are still alive, including objects of its subclasses. A count of zero is necessary before an unload, but not enough, because the registries still point into the library. Neither `Class_unregister()` nor `Signature_unregister()` can see methods that a plugin added to classes it did not define, for example a method added to a host class with `codac_sig()` or `method$()`. Those method tables keep pointers into the plugin, and the first call after `dlclose` crashes. The plugin must track every such method itself and remove each one before it is unloaded, with `codac_sig(Class_Host,sig,0)`, while that class is quiet. Also check the result of each `Signature_unregister()` call: `CodaUnreg_Busy` means a class still implements the signature, and the plugin must not be unloaded yet.

Give every class a name that no other plugin or host class uses, for example by starting it with the plugin's name. The registry holds one class for each name, so when two plugins both define `Widget`, the one loaded last replaces the first without a message. Looking up `Widget` by name then finds only the last one. `Class_unregister()` on the first returns `CodaUnreg_NotFound` even while its objects are alive, so that result does not mean the first plugin is safe to unload. `Signature_unregister()` does not check the first class either, and can return `CodaUnreg_OK` while that class still implements the signature. Keep the first plugin loaded until the process ends. Loading both with `RTLD_GLOBAL` can be worse: on Linux the second plugin can end up using the first one's class record, and method calls then abort with "does not respond to". `RTLD_LOCAL` avoids that, but not the clash in the registry.

A class must be quiet while methods are added to it: no other thread may be calling methods on objects of that class, or creating them, at the same time. Method calls read the class's method table without a lock, and adding a method can rebuild the table and free the old one, so a call running on another thread can read freed memory. `Coda_C_Locker` does not prevent this. It matters when a plugin loaded at run time adds methods to a class that is already in use, such as a host class; a plugin that only defines new classes of its own is safe to load while the program runs, because nothing calls those classes yet.

## The dictionary hash seed is not a secret

The built-in hash is FNV-1a with a final mix, and a seed chosen once per run, before `main`, picks its multiplier, so the keys that collide differ from run to run. The seed comes from the time, the processor clock and two memory addresses. This makes a file of keys prepared to collide harmless in ordinary cases, but it is not cryptographic protection. Someone who can probe a running program many times might work the seed out, and some specially made keys of 512 or more characters collide under every seed. The time grows with the square of the number of keys, so it takes a large file to cause a long delay: in testing on Linux, 4,096 such keys (25 MB) took 0.4 seconds to load, 8,192 (55 MB) took 1.6 seconds and 16,384 (118 MB) took 6.4 seconds. Keys of 256 characters do the same under about half of the seeds, at half the size. Chosen keys that do collide only cost time, but building a dictionary of n such keys takes time proportional to n². A server that takes keys from strangers should limit their length, or pass a keyed hash such as SipHash, with a random key, to `Dictionary_hash()`. Call it once after creating the dictionary; automatic hashing at 32 keys keeps a hasher that is already set.

A child made by `fork` keeps the seed of its parent.

## Iteration order

`Dictionary_AllKeysC` returns keys in the order they were added. `Dictionary_scan` and `Dictionary_next` walk newest to oldest. Hash mode does not change either order. Do not add or remove keys while walking.

## Building

- Compilers: gcc or clang with `-std=gnu17`. The header uses statement expressions, `$` in identifiers and zero-length arrays.
- Linking: from 3.7 the shared library links the math library itself, so `-lcoda-c` is enough. Version 3.6 and earlier need `-lm` after `-lcoda-c` (see [USAGE.md](USAGE.md#1-build-and-install)).
- Windows support is experimental: compile `coda-c.c` into your program with MinGW-w64 gcc or clang (see [USAGE.md](USAGE.md#1-build-and-install)). Only 64-bit is tested, by the GitHub tests of this repository. Microsoft's `cl` compiler, `make` and `make install` are not supported there. The test suite runs in MSYS2 (see [TESTING.md](TESTING.md#running-the-suite)).

## 32-bit systems

Coda-C is made for 64-bit systems and tested on them, and the numbers in these documents are for 64-bit. On a 32-bit system the header in front of each object is 12 bytes instead of 16. `malloc` returns an address that is a multiple of 8, so an object starts 4 bytes past one. A `double` or `huge` in it is then aligned to 4 bytes, not 8.

| Field in an object | 32-bit Intel | 32-bit ARM (version 7) |
| --- | --- | --- |
| `double` or `huge` | works | works |
| `_Atomic huge` | works | crashes with a bus error |
| An array of `huge` in a loop, built with `-O3 -mfpu=neon` | works | can crash with a bus error |

These were tried with gcc 13. The ARM programs ran in the QEMU emulator, not on an ARM computer. Older ARM and other 32-bit processors may not allow a plain `double` or `huge` at such an address either.

In a subclass object, the part in front is aligned to 4 bytes even when it passes `SubClassOk()`, and padding does not change that. If a field needs 8 bytes on 32-bit ARM, keep it in memory from `allocC`, which has no header, and store the pointer in the object. Release that memory with `freeC` in the class's `dtor`.

## Naming

Class functions use the name `Class_function`, so class and function names share the global namespace of your program. The macro `class` is defined only between `#define class Name` and `#undef class`, so keep those pairs around every class definition. The short macros `$`, `_`, `_$` and `ei` are off by default, so they cannot collide with your code unless you define `CODA_C_RAW` with bit 1 set.

`coda-c.h` marks the C function `sprintf` as deprecated on macOS, Linux and Windows, so a program that includes it and calls `sprintf` gets a compiler warning. Use `snprintf`, or define `CODA_C_RAW` with bit 2 set to turn the warning off (see [API.md](API.md#coda_c_raw)).

## Known issues

As of version 4.5. These were found by running the library under AddressSanitizer and UBSan and by reading the source.

| Issue | Effect | Workaround |
| --- | --- | --- |
| Subclass storage not a multiple of 16 bytes | The parts of the object behind it are not aligned the way `malloc` would align them. With a multiple of 8 this matters only for a base class with a field that needs 16, such as `long double` or a SIMD vector, which can crash on any CPU. With other sizes, for example a `short`, the next object header is misaligned too: many CPUs allow that, stricter ones may fault, and UBSan reports it. | Add `SubClassOk();` after every subclass that has storage of its own, which turns the mistake into a compile error. Pad the storage to a multiple of 16 bytes. On 32-bit systems the check is for 8 bytes, and passing it does not give full alignment, see [32-bit systems](#32-bit-systems). |
| Retain count saturates silently | See [Retain counts](#retain-counts). | Keep sharing under 65,535. |
| `coda-h` reads C line by line, not with a full parser | Some valid definitions get no prototype, without a message: a function whose arguments go on to the next line after a `(`, after a comment, or before a line that starts with a comma, and a function that returns a function pointer. For `int a=1, b=2;` only `a` is declared. | Put the arguments on one line, or end each unfinished line with a comma. Declare one variable per line. A missing prototype shows up as a compile warning or error. |
| `coda-h` loses the platform check of some `//\|` lines | After a nested `#endif`, or in an `#else` branch, the line is declared on every system. | See [CODA-H.md](CODA-H.md#what-it-picks-up). |
| `coda-h` and function pointer arguments of `OSig$` | An argument such as `void (*cb)(int)` is reported as malformed, and the signature is skipped. | Use a `typedef` for the function pointer type. |
| `coda-h` copies source lines into fixed buffers | A very long source line, a function parameter over 511 characters or a function with more than 20 parameters can abort the generator. | Keep source lines under 255 characters in the files `coda-h` reads. |
