# Examples

The `examples/` folder holds eight small programs, and the `unplug/` folder holds one larger example in four files. Each program ends with a comment showing its expected output. This page says what each one teaches, and shows the output from a real run on 4.4.

## Building and running

With the library installed:

```sh
cc -std=gnu17 examples/shapes.c -lcoda-c -o shapes
./shapes
```

Without installing, compile the library source along with the example:

```sh
cc -std=gnu17 -I. examples/shapes.c coda-c.c -lm -o shapes
```

`sortlines` and `wordcount` read standard input. The `unplug` example has its own build script, described [below](#unplug).

| Example | Teaches | Read it after |
| --- | --- | --- |
| `aperson.c` | A class with a destructor, properties and a constructor | [USAGE §8](USAGE.md#8-defining-classes) |
| `xyzperson.c` | A subclass overriding a virtual function and calling `super_` | [USAGE §9](USAGE.md#9-virtual-calls-and-subclasses) |
| `shapes.c` | Inheritance and polymorphism with `double` results | [USAGE §9](USAGE.md#9-virtual-calls-and-subclasses) |
| `containers.c` | Mixed containers, `ToContainer`, `Object_Counter` | [USAGE §12](USAGE.md#12-finding-leaks) |
| `jsonout.c` | Adding a new virtual function to the library's own classes | [OBJECT_MODEL](OBJECT_MODEL.md#virtual-calls) |
| `wordcount.c` | A `Dictionary` counting words with a custom `Int4` class | [USAGE §5](USAGE.md#5-dictionaries) |
| `sortlines.c` | An `Array` of strings sorted with `qsort` on `Array_rawAddress` | [USAGE §4](USAGE.md#4-arrays) |
| `codainfo.c` | Listing registered classes, signatures and versions | [OBJECT_MODEL](OBJECT_MODEL.md#class-registration) |
| `unplug/` | Loading a plugin class, unloading it with `Class_unregister()`, and loading it again | [OBJECT_MODEL](OBJECT_MODEL.md#unloading-a-plugin) |

## aperson.c

Defines `Person` with a `Char` name and an `int` age. The destructor frees the name, and `Person_WithName` is a constructor.

```text
Hello, my name is Alice and I am 30 years old.
Hello, my name is Alice and I am 31 years old.
_ name was destroyed!
```

## xyzperson.c

`XyzShoutingPerson` extends `XyzPerson`. Its `saySomething` upper-cases the greeting and passes it to the superclass's version with `super_`.

```text
Hello, world!
HELLO, WORLD!
```

## shapes.c

`Circle` and `Rectangle` inherit from `Shape` and each implement `calculate_area` and `calculate_perimeter`. One function prints the details of any `Shape` by calling those through `obj_`.

```text
---       Circle  Details  Color:Blue      Area: 78.54  Perimeter: 31.42  ---
---    Rectangle  Details  Color:Green     Area: 24.00  Perimeter: 20.00  ---
```

## containers.c

Puts a string, string constants, a `NULL`, an object array, a `Void` block and a dictionary into one `Array`, prints the whole thing with `ToContainer`, and shows that `Object_Counter` returns to its starting value.

```text
Object Count: 7
Array list:  (red, blue, green, <Null>, Crazy[7], Void[5], {Key2 : 7.89, Key1 : 3.14})
list info.:  Array[7] <Dynamic object array>
Object Count: 7
Final  Count: 0
```

## jsonout.c

Defines a `JSON_out` signature and implements it for `Dictionary`, `Array` and `Char`, the library's own classes. A nested employee record then prints itself as JSON. The string output is simple and does not escape quotes or control characters.

```text
{
    "name" : "Jane Doe",
    "email" : "jane.doe@example.com",
    "roles" : [ "Admin", "User" ],
    "address" : {
        "city" : "Atlanta",
        "zipcode" : "30301"
        }
    }
```

## wordcount.c

Reads words from standard input and counts them in a `Dictionary` whose values are a small `Int4` class. Run with `printf 'the quick brown fox\njumps over the quick dog\n' | ./wordcount`. Words appear newest first, the order `Dictionary_scan` walks.

```text
dog=1  over=1  jumps=1  fox=1  brown=1  quick=2  the=2  
```

## sortlines.c

Reads lines into an `Array` and sorts the underlying pointer vector with `qsort`. Run with `printf 'pear\napple\nfig\n' | ./sortlines`.

```text
apple
fig
pear
```

## codainfo.c

Lists every registered class with its `Info` text, every registered signature, and the version registry. Its output is about twenty lines and changes as you add classes and signatures, so run it to see your own program's registry.

## unplug

A folder with four files that load a plugin class, use it, unload it and load it again.

| File | Role |
| --- | --- |
| `base.c` | The library the program links: class `Base` and the signature `val` |
| `plugin.c` | The plugin: class `Plugin` (a subclass of `Base`), a new signature `describe`, and `plugin_unload()` |
| `host.c` | The program: `dlopen`, use, check the instance count, unload, `dlclose`, repeat |
| `build.sh` | Builds the three libraries and the program, then runs it |

`plugin_unload()` calls `Class_unregister()` and `Signature_unregister()`. The host calls `dlclose` only when it returns 0. While an object of the plugin's class is alive it returns `CodaUnreg_Busy` (1) and nothing is removed, so the host frees the object and tries again.

It runs on Linux and macOS. From the `unplug` folder run `sh build.sh`, and `sh build.sh clean` to remove what it built. It compiles `../coda-c.c` into a library, so it works without installing Coda-C. Set `CODA` to the Coda-C source folder if the example is somewhere else. The program prints this, once for each of its two rounds:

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
  loaded: Plugin registered=1, signature describe=1
  used: kind=Plugin val=1008 describe=Plugin part n=0
  live Plugin objects: 1, plugin_unload() says 1 (1 = busy)
  live Plugin objects: 0
  plugin_unload() says 0 (0 = ok)
  after unload: Plugin registered=0, signature describe=0
  dlclose done, registries still fine: 11 classes
done
```
