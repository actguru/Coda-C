# The Coda-C object model

How Coda-C objects, classes and virtual calls work underneath. You do not need this to use the library, but it explains the rules in [USAGE.md](USAGE.md) and helps when you debug or contribute.

This page describes the implementation of Coda-C 4.5 on a 64-bit system. Treat the layout as an implementation detail that can change between versions. Code that only uses the functions in [API.md](API.md) is not affected.

## Objects and their header

Every object is one block of memory with a 16-byte header in front of the storage. The pointer you hold, the `Obj`, points just past the header.

```text
allocation start
|
v
+------------------+---------------------------+
| header (16 bytes)| storage (size bytes)      |
+------------------+---------------------------+
                   ^
                   the Obj / Char / Array pointer you hold
```

The header holds:

| Field | Size | Meaning |
| --- | --- | --- |
| `clas` | 8 bytes | Pointer to the object's class record. |
| `size` | 24 bits | Size in bytes of this object's storage. |
| `fsegs` | 8 bits | How many superclass parts follow this one. 0 for a plain object. |
| `count` | 16 bits, atomic | The retain count. |
| `metasize` | 16 bits | Distance from the object pointer back to the start of the allocation. |

Memory is allocated with `calloc`, so new objects start zeroed. `Object_Counter` goes up by one for each allocation and down by one when an object is destroyed. When `Memory_SecurityOn` is true (the default), the whole block is overwritten with zeros before it is freed. Dictionary keys are not objects and are not cleared (see [LIMITS.md](LIMITS.md#clearing-freed-memory)).

The 16-bit retain count, the 24-bit size and the 16-bit `metasize` are the source of the limits in [LIMITS.md](LIMITS.md): 65,535 references, 16,777,215 bytes per object, and just under 65,520 bytes of subclass storage ahead of the root class.

## String constants

`Os("text")` builds the string `"\0\0text"` and yields a pointer to the `t`. The two zero bytes in front are where an object's `metasize` field would be. Every function that takes an object looks at those two bytes first. If both are zero, the value is a constant: its class is `ConstChar`, it has no header and no retain count, and keeping or freeing it does nothing.

This is also why a plain C string must never be passed where an object is expected. The library would read two bytes in front of it that belong to something else.

## Classes and subclasses

A class is described by a record, the `CodaCLASS` struct in `coda-c.h`:

| Member | Meaning |
| --- | --- |
| `dtor` | Destroys this class's own fields. |
| `kClass` | The class name, returned by `kindO`. |
| `superClass` | The superclass record, or `NULL` for a root class. |
| `etor`, `ekeep` | For containers: release and retain one element. |
| `size` | `sizeof` the class's storage. |
| `superNel` | How many units of the superclass's storage this class uses. 1 for every class made with `CodaClass`. |
| `bits` | Special-class marker, see below. |
| `itor` | Initializes a new object. |
| `kize` | For variable-size classes: the fixed part of the storage. |
| `classObject` | The class's own object. Holds its table of virtual functions. |
| `properties` | An optional dictionary for class properties. `CodaClass` sets it to 0. |

### Class bits

| `bits` value | Name | Meaning |
| --- | --- | --- |
| -1 | `bits_Root` | A root class. The base of an inheritance chain. |
| -2 | `bits_Trans` | A transparent subclass. It adds functions but no storage. `ConstChar` is one. |
| 3 | `bits_Zerok` | Objects of this class may be created with a count of 0. |
| 4 | `bits_Etor2` | The `etor` and `ekeep` hooks also receive the container. |

### Variable-size classes (`kize`)

For most classes `newOC(class,n)` makes an array of `n` storage units. For a class with a `kize`, the storage is the fixed `kize` bytes plus `n` extra bytes. `Char` and `Keyword` work this way: a `Keyword` is a small struct followed by the key text.

### Subclass objects

A subclass object is a single allocation holding one part for each class in its chain, and each part has its own header. The most derived part comes first in memory, followed by the parts of its superclasses.

```text
+--------+-----------+--------+-----------+
| header | Savings   | header | Account   |
| (Sav.) | storage   | (Acct.)| storage   |
+--------+-----------+--------+-----------+
         ^                    ^
         Savings pointer      Account part (superO of the Savings pointer)
```

- The pointer from `newO(Savings)` points at the most derived part. This is the object's *normal address*.
- `superO(obj)` steps to the next part. `spindleO(obj,&Isa_Account)` finds the part for a given class. `normalO(obj)` goes back to the normal address.
- A virtual function implemented by `Account` receives the `Account` part as its `self`, even when you called it on a `Savings`. That is why code in a base class that will be subclassed must reach its fields through `self$`, which the `$` property macros do.
- Each header is 16 bytes, so the storage of every part except the last (the root class's) must be a multiple of 16 bytes, the alignment `malloc` gives, for the parts after it to be aligned for any type. `SubClassOk()` checks this at compile time for the subclass it follows (on 32-bit systems it checks 8). The library does not add padding itself. A base class can have any size, since nothing follows it, which is why the `xyzperson.c` example can use a one-byte base.

### Classes that must not be subclassed

`Array`, `CArray`, `Dictionary` and `CDictionary` must not be subclassed, either transparently (`CodaClassTransC()`) or with storage of their own. A transparent subclass replaces the class record in the container's header, and the container retains and releases its elements through that record's `ekeep` and `etor` hooks, which `CodaClassTransC()` sets to 0: elements are not retained, and the container keeps dangling pointers once their owners release them. A subclass with storage puts its own part in front of the container's, so `Array_` and `Dictionary_` functions given the object reach the wrong part. To add behavior, wrap the container in a class of your own that holds it as a field.

### Changing a base class without rebuilding its subclasses

Because each class keeps its own part of the object, a subclass does not contain its base class's storage. No field offset in the subclass depends on the size of the base. The size of each part is recorded in the class record at run time, and `newO` builds the object from those sizes. So the author of a base class can add fields, even in a shared library, and subclasses compiled earlier keep working. With the nested-struct pattern in C, where the subclass struct embeds the base struct, every subclass must be recompiled when the base grows.

This was checked with the two files below. `sub.c` was compiled once. `base.c` was built twice, as a shared library, with a one-field base and with a base of about 200 bytes. The same `subapp` binary ran against each library with no relinking.

`base.c`, compiled with and without `-DBIG`:

```c
#define CODA_C_RAW 1
#include <coda-c.h>
typedef int OSig$(val,int x);
#ifdef BIG
struct Base_ { int a; double pad[20]; char tag[40]; };   // v2: base class grew
#else
struct Base_ { int a; };                                  // v1
#endif
#define class Base
CodaClassZerosC();
CodaClass(Base,struct Base_,Root);
method$(int,val,int x) { return x+self->a; }
void $(set_a,int v) { self->a=v; }
int  $(get_a) { return self->a; }
#undef class
```

`sub.c`:

```c
#include <coda-c.h>
typedef int OSig(val)(Obj,int x);   // declaration only: base.c defines the signature constant
extern ConstChar sig_val;
CodaClassDef(Base,struct Base_,Root);          // Base is incomplete here: Sub never touches its fields
void Base_set_a(Base self,int v);
int  Base_get_a(Base self);

struct Sub_ { huge n,unused; };                // padded to 16 bytes for SubClassOk()
#define class Sub
CodaClassZerosC();
CodaClass(Sub,struct Sub_,Base);
method$(int,val,int x) { return super_(val,self,x)+(int)self->n; }
SubClassOk();
#undef class

int main(void) {
	cleanO Sub s=newO(Sub);
	s->n=100;
	Base b=spindleO(s,&Isa_Base);
	Base_set_a(b,7);
	printf("val=%d a=%d basePart=%d bytes subPart=%d bytes\n",obj_(val,s,1),Base_get_a(b),sizeO(b),sizeO(s));
	}
```

```sh
cc -std=gnu17 -fPIC -shared       base.c -o v1/libbase.so -lcoda-c
cc -std=gnu17 -fPIC -shared -DBIG base.c -o v2/libbase.so -lcoda-c
cc -std=gnu17 sub.c -o subapp -Lv1 -lbase -lcoda-c
LD_LIBRARY_PATH=v1 ./subapp
LD_LIBRARY_PATH=v2 ./subapp
```

Output:

```text
val=108 a=7 basePart=4 bytes subPart=16 bytes
val=108 a=7 basePart=208 bytes subPart=16 bytes
```

The rules for this to hold:

- The subclass reaches the base only through its functions and virtual calls. In `sub.c`, `Base` is an incomplete type, so reading a base field would not compile. If a subclass reads base fields directly, it must be rebuilt when they change.
- Changing or removing a virtual function's signature still breaks callers and implementers.
- A subclass must still be rebuilt when its own storage changes.
- The class record, `Isa_Base`, is the only symbol the subclass needs from the base class.

### Containers

A container class gives the library two hooks, `ekeep` to retain an element and `etor` to release one. `Array` uses `keepO` and `freeO`. `CArray` and `CDictionary` define neither, which is why they never retain or free their contents. A class with `bits_Etor2` has hooks that also receive the container, for elements whose cleanup depends on it.

## Virtual calls

Each class owns a small hash table, in its class object, mapping signatures to functions. A signature is identified by the **address** of its key constant (`sig_name`), not by the characters in it.

- `method$` and `CodaSig` insert `signature -> function` into the class's table, at program start.
- `obj_(name,obj,...)` looks `sig_name` up in the object's class, then in its superclass, and so on up the chain. The first match is called with the matching part of the object as `self`.
- `super_(name,obj,...)` starts the same search one class above the current one.
- If nothing matches, `obj_` aborts with `does not respond to`. `OResponds` does the same search and returns the function or `NULL` instead.

Because the key is compared by address, each signature must have exactly one definition (`typedef ... OSig$(name,...)`, which creates the global `sig_name`) and `extern ConstChar sig_name;` declarations everywhere else. The [`coda-h`](CODA-H.md) tool maintains those declarations.

## Class registration

`CodaClass(...)` ends with a function marked as a constructor, so every class registers itself in `Class_dictionary_unlocked()` before `main` runs. Signatures register in `Signature_dictionary_unlocked()` the same way. The `examples/codainfo.c` program prints both.

### Loading classes from a plugin

Classes register themselves from a constructor function, so a shared library that is loaded with `dlopen` at run time adds its classes and signatures to the registries as it loads. The host can then find a class by name, create objects of it and call its virtual functions without any compile-time knowledge of it. The plugin below subclasses `Base`, which lives in a separate library the host links, overrides `val`, and defines a new signature, `describe`, that the host has never seen.

A class must be quiet while methods are added to it: no other thread may be calling methods on objects of that class, or creating them, at the same time. Method calls read the class's method table without a lock, and adding a method can rebuild the table and free the old one, so a call running on another thread can read freed memory. `Coda_C_Locker` does not prevent this. It matters when a plugin loaded at run time adds methods to a class that is already in use, such as a host class; a plugin that only defines new classes of its own is safe to load while the program runs, because nothing calls those classes yet.

`plugin.c`:

```c
#include <coda-c.h>
typedef int OSig(val)(Obj,int x);          // declared by the host's Base library
extern ConstChar sig_val;
typedef Char OSig$(describe);              // a NEW signature, defined by the plugin
CodaClassDef(Base,struct Base_,Root);      // Base is incomplete here: the plugin never touches its fields

struct Plugin_ { huge n,unused; };         // padded to 16 bytes for SubClassOk()
#define class Plugin
CodaClassZerosC();
CodaClass(Plugin,struct Plugin_,Base);
method$(int,val,int x) { return super_(val,self,x)+1000; }
method$(Char,describe) { return Char_F("Plugin part n=%lld",(long long)self->n); }
SubClassOk();
#undef class
```

`host.c`:

```c
#include <coda-c.h>
#include <dlfcn.h>
typedef int OSig(val)(Obj,int x);
extern ConstChar sig_val;
CodaClassDef(Base,struct Base_,Root);
void Base_set_a(Base self,int v);

static int classes(void) { return Dictionary_count(Class_dictionary_unlocked()); }

int main(int argc,char **argv) {
	int do_close=(argc>1); setvbuf(stdout,0,_IOLBF,0);
	printf("classes before dlopen: %d, has Plugin: %d\n",classes(),Dict_sub(Class_dictionary_unlocked(),"Plugin")!=0);
	void *h=dlopen("./plugin.so",RTLD_NOW|RTLD_GLOBAL);
	if (!h) { printf("dlopen failed: %s\n",dlerror()); return 1; }
	printf("classes after dlopen:  %d, has Plugin: %d\n",classes(),Dict_sub(Class_dictionary_unlocked(),"Plugin")!=0);

	Obj cls=Dict_sub(Class_dictionary_unlocked(),"Plugin");           // find the class by name
	{ cleanO Obj o=Memory_newO(cls,1);                      // create an object of a class the host never saw
	  Base b=spindleO(o,&Isa_Base); Base_set_a(b,7);
	  Obj part=0; Char (*desc)(Obj)=ORespond3(o,Signature_fromString("describe"),&part,0,0);   // new signature, by name
	  cleanO Char text=desc(part);
	  printf("kind=%s isa Base=%d val=%d describe=%s\n",kindO(o),OisaClass(o,OClass(Base)),obj_(val,o,1),text); }

	if (do_close) {
		dlclose(h);
		printf("after dlclose: Plugin still registered: %d\n",Dict_sub(Class_dictionary_unlocked(),"Plugin")!=0);
		Obj stale=Dict_sub(Class_dictionary_unlocked(),"Plugin");
		fflush(stdout);
		printf("touching the stale class record: %s\n",classO(stale)->kClass);   // reads unmapped memory?
		}
	}
```

```sh
cc -std=gnu17 -fPIC -shared base.c   -o libbase.so -lcoda-c
cc -std=gnu17 -fPIC -shared plugin.c -o plugin.so  -lcoda-c
cc -std=gnu17 host.c -o host -L. -lbase -lcoda-c -ldl
LD_LIBRARY_PATH=. ./host
```

Output:

```text
classes before dlopen: 11, has Plugin: 0
classes after dlopen:  12, has Plugin: 1
kind=Plugin isa Base=1 val=1008 describe=Plugin part n=0
```

`val=1008` is the base part (1 + 7) plus the plugin's override (1000), reached through `super_`. This program was run under AddressSanitizer and UBSan with no reports.

### Unloading a plugin

A plugin can be unloaded once nothing in the library points into it. `Class_unregister()` does the class part. The plugin exports one function, `plugin_unload()`, that calls it and removes the signatures the plugin defined. The host calls it, and calls `dlclose` only when it returns 0.

`Class_unregister(&Isa_Plugin)`:

1. refuses with `CodaUnreg_Busy` if `Class_instanceCount()` is above zero (the count includes objects of subclasses);
2. refuses with `CodaUnreg_Subclassed` if a registered class from another library derives from the class;
3. removes the class from the class dictionary;
4. frees the class's method table and its properties dictionary.

When it refuses it changes nothing, so the host can free the objects and try again. Then `Signature_unregister("describe")` removes each signature that the plugin defined. It refuses (returns `CodaUnreg_Busy`) while a registered class still implements the signature, so it can never remove one that another library uses, such as `val`.

Neither `Class_unregister()` nor `Signature_unregister()` can see methods that a plugin added to classes it did not define, for example a method added to a host class with `codac_sig()` or `method$()`. Those method tables keep pointers into the plugin, and the first call after `dlclose` crashes. The plugin must track every such method itself and remove each one before it is unloaded, with `codac_sig(Class_Host,sig,0)`, while that class is quiet. Also check the result of each `Signature_unregister()` call: `CodaUnreg_Busy` means a class still implements the signature, and the plugin must not be unloaded yet.

`plugin.c` (the new part; the class is the same as above):

```c
// Returns 0 when the plugin may now be dlclose()d, or why not: Class_unregister() codes 1 = objects alive,
// 2 = another class derives from Plugin. Call it from one thread, or install Coda_C_Locker, and do not
// use the plugin's classes afterwards.
int plugin_unload(void) {
	int why=Class_unregister(&Isa_Plugin);       // checks the instance count and the subclasses, frees the method table
	if (why) return why;
	Signature_unregister("describe");            // the plugin's own signature; "val" belongs to Base and would be refused
	return 0;
	}
```

`host.c`:

```c
// host.c: load a plugin, use it, check it is idle, unload it, and load it again.
#include <coda-c.h>
#include <dlfcn.h>
typedef int OSig(val)(Obj,int x);
extern ConstChar sig_val;
CodaClassDef(Base,struct Base_,Root);
void Base_set_a(Base self,int v);

static int registered(void) { return Dict_sub(Class_dictionary_unlocked(),"Plugin")!=0; }

static void use(void) {
	Obj cls=Dict_sub(Class_dictionary_unlocked(),"Plugin");        // find the class by name
	cleanO Obj o=Memory_newO(cls,1);
	Base b=spindleO(o,&Isa_Base); Base_set_a(b,7);
	Obj part=0; Char (*desc)(Obj)=ORespond3(o,Signature_fromString("describe"),&part,0,0);
	cleanO Char text=desc(part);
	printf("  used: kind=%s val=%d describe=%s\n",kindO(o),obj_(val,o,1),text);
	}

int main(void) {
	setvbuf(stdout,0,_IOLBF,0);
	for(int round=1;round<=2;++round) {
		printf("round %d\n",round);
		void *h=dlopen("./plugin.so",RTLD_NOW|RTLD_GLOBAL);
		if (!h) { printf("dlopen failed: %s\n",dlerror()); return 1; }
		int (*unload)(void)=(int (*)(void))dlsym(h,"plugin_unload");
		printf("  loaded: Plugin registered=%d, signature describe=%d\n",registered(),Signature_fromString("describe")!=0);
		use();

		Obj cls=Dict_sub(Class_dictionary_unlocked(),"Plugin");
		Obj held=Memory_newO(cls,1);                                    // an object that outlives use()
		CodaCLASS *rec=classO(cls);
		printf("  live Plugin objects: %lld, plugin_unload() says %d (1 = busy)\n",(long long)Class_instanceCount(rec),unload());
		freeO(held);
		printf("  live Plugin objects: %lld\n",(long long)Class_instanceCount(rec));

		int why=unload();
		printf("  plugin_unload() says %d (0 = ok)\n",why);
		if (why) return 1;
		printf("  after unload: Plugin registered=%d, signature describe=%d\n",registered(),Signature_fromString("describe")!=0);
		dlclose(h);
		printf("  dlclose done, registries still fine: %d classes\n",Dictionary_count(Class_dictionary_unlocked()));
		}
	printf("done\n");
	return 0;
	}
```

Build and run as above, with the host linked to `libbase.so` and `libcoda-c.so`. Output:

```text
round 1
  loaded: Plugin registered=1, signature describe=1
  used: kind=Plugin val=1008 describe=Plugin part n=0
  live Plugin objects: 1, plugin_unload() says 1 (1 = busy)
  live Plugin objects: 0
  plugin_unload() says 0 (0 = ok)
  after unload: Plugin registered=0, signature describe=0
  dlclose done, registries still fine: 11 classes
round 2
  (the same: the plugin loads again after being unloaded)
done
```

This program was run under AddressSanitizer, LeakSanitizer and UBSan with no reports. Not covered by the example: methods the plugin added to classes it does not own (remove each one), version strings it registered with `Version_register()` (remove each with `Dict_set(Version_dictionary_unlocked(),key,0)`), objects created by other threads while the unload runs, and installing `Coda_C_Locker` when other threads use the registries.

Rules for plugins:

- **Find a class by name with `Dict_sub(Class_dictionary_unlocked(),"Name")`.** Create objects with `Memory_newO(classobject,1)`.
- **Look up a new signature by name with `Signature_fromString`.** The library matches a signature by its registered constant, not by the text, so `ORespond3(obj,"describe",...)` with an ordinary string literal aborts with "does not respond". Use `ORespond3(obj,Signature_fromString("describe"),&part,0,0)`. The result is the function pointer, and `part` is the object part to pass to it.
- **Never `dlclose` a plugin that defined classes or signatures before `Class_unregister()` and `Signature_unregister()` have run.** After a bare `dlclose` the class record and the signature constants stay in the registries and point at unmapped memory, and the next use of them crashes. Free every object of the plugin's classes first.
- **Load plugins from one thread at a time, or install `Coda_C_Locker`.** The registries are not locked unless you set that hook (see below).

### Loading plugins from several threads

Classes that register in constructors before `main` need no lock. If threads may call `dlopen` or register classes while others run, install a lock hook once, at the start of `main`, before any thread starts or any plugin is loaded:

```c
#include <pthread.h>
#include <coda-c.h>

static pthread_mutex_t registry_mutex=PTHREAD_MUTEX_INITIALIZER;
static void registry_lock(bool lockit) {
	if (lockit) pthread_mutex_lock(&registry_mutex);
	else        pthread_mutex_unlock(&registry_mutex);
	}

int main(void) {
	Coda_C_Locker=registry_lock;   // protects class, signature and version registration
	// ... start threads, load plugins ...
	}
```

The library never calls the hook from inside a locked region, so an ordinary mutex is enough. The hook covers registration only, so read `Class_dictionary_unlocked()` and its relatives while no other thread is registering, or under your own lock. See [LIMITS.md](LIMITS.md#threads).

## Array internals

An `Array` stores its elements in one block of pointers with spare room at the front and the back. Inserting or removing at either end moves nothing. The block grows by a factor of 1.6 when full and shrinks when it is a tenth full or less. The storage is ordinary `calloc` memory, not an object, which is why an array can hold more than the 16 MB single-object limit.

## Dictionary internals

A `Dictionary` keeps its entries in a linked list, newest first, so scanning always works. When it reaches 32 keys it adds an open-addressing hash index over the same entries, using a hash based on FNV-1a with a seed that is different in each run. Deleted slots are marked and reused, and the index is rebuilt when it fills or becomes much larger than needed. Lookup in the index compares the key text, so collisions only slow things down.
