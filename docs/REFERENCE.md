# Coda-C function reference

Generated from `coda-c.h` 4.5 and the entries in `entries.txt` by `mangen.py`. Do not edit by hand.

## Array

### `Array_get_count`, `Array_count`

Number of elements in an array.

```c
int Array_get_count(Array self);
int Array_count(Array self);
```

Returns how many elements `self` holds. `Array_count()` is a macro for `Array_get_count()`.

**Returns.** The element count, or 0 if `self` is `NULL`.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("x"));
Array_add(a,Os("y"));
printf("%d %d\n",Array_count(a),Array_count(NULL));
```

See also: [`Array_addObject`](#array_addobject-array_add), [`Array_subInt`](#array_subint-array_sub)

### `Array_addObject`, `Array_add`

Add an object to the end of an array.

```c
void Array_addObject(Array self, Obj obj);
void Array_add(Array self, Obj obj);
```

Appends `obj` to `self`. The array keeps its own reference, so the caller still owns its reference and must release it. To hand the caller's reference to the array instead, use `Array_takeObject()`. `Array_add()` is a macro for `Array_addObject()`.

**Returns.** nothing. Appending cannot fail.

**Notes.** Array, CArray, Dictionary and CDictionary must not be subclassed, transparently or with storage. A transparent subclass replaces the class record that holds their element hooks, so its elements are not retained and the container keeps dangling pointers. A subclass with storage puts its own part in front of the container's, so the container functions are handed the wrong part. Wrap the container in a class of your own instead.

```c
cleanO Array a=newO(Array);
cleanO Char s=Char_Value("one");
Array_add(a,s);
printf("%d %d\n",Array_count(a),countO(s));
```

See also: [`Array_takeObject`](#array_takeobject-array_take), [`Array_insertAt`](#array_insertat), [`Array_subInt`](#array_subint-array_sub), [`Memory_free`](#memory_free-freeo)

### `Array_takeObject`, `Array_take`

Give an object to an array.

```c
bool Array_takeObject(Array self, Obj obj);
bool Array_take(Array self, Obj obj);
```

Appends `obj` to `self` and takes over the caller's reference to it, so the caller must not release it. It is the usual way to add a newly created object. `Array_take()` is a macro for `Array_takeObject()`.

**Returns.** true. Appending cannot fail.

```c
cleanO Array a=newO(Array);
Array_take(a,Char_Value("two"));
printf("%s %d\n",(char *)Array_sub(a,0),countO(Array_sub(a,0)));
```

See also: [`Array_addObject`](#array_addobject-array_add), [`Char_Value`](#char_value)

### `Array_subInt`, `Array_sub`

Get an element of an array.

```c
Obj Array_subInt(Array self, int ix);
Obj Array_sub(Array self, int ix);
```

Returns the element at index `ix`, counting from 0. The caller does not own the result; `keepO()` it to keep it past the life of the array. `Array_sub()` is a macro for `Array_subInt()`.

**Returns.** The element, or `NULL` if `ix` is negative or not less than the element count.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("x"));
printf("%s %s\n",(char *)Array_sub(a,0),Array_sub(a,1)?"set":"NULL");
```

See also: [`Array_get_count`](#array_get_count-array_count), [`Array_addObject`](#array_addobject-array_add)

### `Array_insertAt`

Insert an object into an array at an index.

```c
bool Array_insertAt(Array self, int index, Obj obj);
```

Inserts `obj` into `self` so that it ends up at `index`, moving later elements up. The array keeps its own reference to `obj`. An `index` equal to the count appends. Inserting at either end is cheap.

**Returns.** true on success. false if `index` is negative or above the count, in which case nothing changes and `obj` is not retained. Earlier builds aborted on a bad index.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("a"));
int ok1=Array_insertAt(a,0,Os("front"));
int ok2=Array_insertAt(a,9,Os("never"));
printf("%d %d %d %s\n",ok1,ok2,Array_count(a),(char *)Array_sub(a,0));
```

See also: [`Array_addObject`](#array_addobject-array_add), [`Array_replaceAt`](#array_replaceat), [`Array_removeAt`](#array_removeat)

### `Array_replaceAt`

Replace an element of an array.

```c
bool Array_replaceAt(Array self, int ix, Obj obj);
```

Replaces the element at `ix` with `obj`. The array retains `obj` and releases the old element.

**Returns.** true on success. false if `ix` is not a valid index, in which case nothing changes and `obj` is not retained.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("old"));
int ok1=Array_replaceAt(a,0,Os("new"));
int ok2=Array_replaceAt(a,1,Os("never"));
printf("%d %d %s\n",ok1,ok2,(char *)Array_sub(a,0));
```

See also: [`Array_insertAt`](#array_insertat), [`Array_removeAt`](#array_removeat)

### `Array_removeAt`

Remove an element of an array.

```c
bool Array_removeAt(Array self, int dix);
```

Removes the element at `dix` and releases it. Later elements move down.

**Returns.** true on success. false if `dix` is not a valid index, in which case nothing changes.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("a")); Array_add(a,Os("b"));
int ok1=Array_removeAt(a,0);
int ok2=Array_removeAt(a,5);
printf("%d %d %d %s\n",ok1,ok2,Array_count(a),(char *)Array_sub(a,0));
```

See also: [`Array_insertAt`](#array_insertat), [`Array_removeLast`](#array_removelast), [`Array_removeBlock`](#array_removeblock)

### `Array_removeLast`

Remove the last element of an array.

```c
bool Array_removeLast(Array self);
```

Removes the last element of `self` and releases it.

**Returns.** true on success, false if the array is empty.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("a"));
int ok1=Array_removeLast(a);
int ok2=Array_removeLast(a);
printf("%d %d\n",ok1,ok2);
```

See also: [`Array_removeAt`](#array_removeat), [`Array_removeAll`](#array_removeall)

### `Array_removeAll`

Remove every element of an array.

```c
void Array_removeAll(Array self);
```

Removes all elements of `self`, releasing each one from the last to the first. It works on arrays of any size.

**Returns.** nothing. An empty array is left as it is.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("a")); Array_add(a,Os("b"));
int before=Array_count(a);
Array_removeAll(a);
Array_removeAll(a);
printf("%d %d\n",before,Array_count(a));
```

See also: [`Array_removeLast`](#array_removelast), [`Array_removeBlock`](#array_removeblock)

### `Array_removeObject`

Remove every occurrence of an object from an array.

```c
int Array_removeObject(Array self, Obj object);
```

Removes every element of `self` that is `object`, compared by address, and releases each one.

**Returns.** The number of elements removed.

```c
cleanO Array a=newO(Array);
cleanO Char s=Char_Value("same");
Array_add(a,s); Array_add(a,Os("other")); Array_add(a,s);
int removed=Array_removeObject(a,s);
printf("%d %d\n",removed,Array_count(a));
```

See also: [`Array_removeAt`](#array_removeat), [`Memory_free`](#memory_free-freeo)

### `Array_removeBlock`

Remove a run of elements from an array.

```c
bool Array_removeBlock(Array self, int dix, int count);
```

Removes `count` elements starting at `dix` and releases them, last to first.

**Returns.** true on success, including `count` 0 at a valid `dix`. false if `count` is negative or the range does not lie inside the array, in which case nothing changes.

```c
cleanO Array a=newO(Array);
for(int j=0;j<5;++j) Array_add(a,Os("x"));
int ok1=Array_removeBlock(a,1,3);
int ok2=Array_removeBlock(a,0,5);
printf("%d %d %d\n",ok1,ok2,Array_count(a));
```

See also: [`Array_removeAt`](#array_removeat), [`Array_removeAll`](#array_removeall), [`Array_insertBlock`](#array_insertblock-array_takeblock)

### `Array_insertBlock`, `Array_takeBlock`

Insert several elements into an array at once.

```c
bool Array_insertBlock(Array self, int index, int count, pointer block);
bool Array_takeBlock(Array self, int index, int count, pointer block);
```

Inserts the first `count` pointers of `block` into `self` at `index`. `Array_insertBlock()` retains each element. `Array_takeBlock()` takes over the caller's references instead, so the caller must not release them.

**Returns.** true on success. false if `count` is less than 1 or `index` is negative or above the count, in which case nothing changes and nothing is retained.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("end"));
pointer block[2]={Os("p"),Os("q")};
int ok1=Array_insertBlock(a,0,2,block);
int ok2=Array_insertBlock(a,9,2,block);
printf("%d %d %d %s\n",ok1,ok2,Array_count(a),(char *)Array_sub(a,1));
```

See also: [`Array_insertAt`](#array_insertat), [`Array_removeBlock`](#array_removeblock)

### `Array_Join`

Combine the Char elements of an array into one string.

```c
Char Array_Join(Array array, char *delimiter);
```

Creates a new string by copying the `Char` elements of `array` in order, with `delimiter` inserted between neighbors. The length of each element is found with `strlen()`.

Elements that are not `Char` objects are skipped and add no delimiter. String constants made with `Os()` count as `Char`. A `NULL` `delimiter` is the same as an empty string.

Use it only with plain `Char` objects and `Os()` constants. A `Char` subclass with its own fields is not skipped, and its fields are read as text.

**Returns.** A new `Char` that the caller must release with `freeO()`. An array with no `Char` elements gives an empty string, and a `NULL` `array` gives `NULL`. `NULL` is also returned, and nothing is allocated, when the result would be longer than the object size limit, `Memory_alocO_max()` (16,777,215 bytes with its terminator).

```c
cleanO Array a=newO(Array);
Array_add(a,Os("one"));
Array_take(a,Char_Value("two"));
cleanO Char s=Array_Join(a,"+");
printf("%s\n",s);
```

See also: [`Array_takeObject`](#array_takeobject-array_take), [`Char_Value`](#char_value), strlen(3)

### `Array_NewBlock`

Create an array from a block of pointers.

```c
Array Array_NewBlock(Array proto, int count, pointer block);
```

`Array_NewBlock()` creates a new array holding the `count` pointers of `block`. The pointers are copied, so the block stays yours. If the array class retains its elements, as Array does, each element is retained. A CArray does not retain them.

`proto` chooses the class of the new array, such as a class object for CArray. `NULL` gives an Array. It must be Array or CArray: these classes must not be subclassed.

**Returns.** The new array. The caller must release it with `freeO()`.

```c
pointer block[2]={Os("a"),Os("b")};
cleanO Array a=Array_NewBlock(0,2,block);
block[0]=Os("zz");
printf("%d %s\n",Array_count(a),(char *)Array_sub(a,0));
```

See also: [`Array_rawAddress`](#array_rawaddress), [`Pointer_NewBlock`](#pointer_newblock), [`Array_addObject`](#array_addobject-array_add)

### `Array_rawAddress`

Get the address of the pointers inside an array.

```c
pointer Array_rawAddress(Array self);
```

`Array_rawAddress()` returns the location of the internal vector of elements, which can be read as an array of pointers, or sorted with `qsort()`.

The address becomes invalid when the array is modified, so use it only until the next change. Do not pass it, or a pointer into it, back to `Array_insertBlock()` or `Array_takeBlock()` on the same array: the insert can move or free the elements while they are being copied.

**Returns.** The address of the first element.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("x"));
Array_add(a,Os("y"));
Pointer v=Array_rawAddress(a);
printf("%s %s\n",(char *)v[0],(char *)v[1]);
```

See also: [`Array_NewBlock`](#array_newblock), [`Array_get_count`](#array_get_count-array_count)

### `Array_get_name`, `Array_name`

Get the name of an array.

```c
Char Array_get_name(Array self);
Char Array_name(Array self);
```

`Array_get_name()` returns the name of `self`, or `NULL` if it has none. `Array_name()` is a macro for it. The name belongs to the array.

**Returns.** The name, or `NULL`.

```c
cleanO Array a=newO(Array);
printf("%d ",Array_name(a)==0);
Array_set_name(a,"people");
printf("%s\n",Array_name(a));
```

See also: [`Array_set_name`](#array_set_name)

### `Array_set_name`

Set the name of an array.

```c
void Array_set_name(Array self, char* name);
```

`Array_set_name()` gives `self` a name that is a copy of `name`. The old name is released. If `name` is `NULL` or an empty string the array has no name.

```c
cleanO Array a=newO(Array);
Array_set_name(a,"people");
Array_set_name(a,"");
printf("%d\n",Array_name(a)==0);
```

See also: [`Array_get_name`](#array_get_name-array_name)

## C helpers

### `cs_length`, `cs_exact`, `cs_strcopy`

Length, comparison and copy of C strings.

```c
cs_length(string);
cs_exact(string1, string2);
cs_strcopy(destination, source);
```

`cs_length()` is a macro for `strlen()` that returns an int. `cs_exact()` is true if the two strings are the same. `cs_strcopy()` is a macro for `strcpy()`, so the strings must not overlap, and it returns the destination.

```c
char buf[8];
cs_strcopy(buf,"coda");
printf("%d %d %d\n",cs_length(buf),cs_exact(buf,"coda"),cs_exact(buf,"Coda"));
```

See also: strlen(3), strcmp(3), strcpy(3)

### `cs_blockCopy`, `cs_blockFill`, `cs_blockZero`, `cs_blockCmp`

Copy, fill, clear and compare blocks of memory.

```c
cs_blockCopy(destination, source, count);
cs_blockFill(destination, character, count);
cs_blockZero(destination, count);
cs_blockCmp(block1, block2, count);
```

These macros call `memcpy()`, `memset()` and `memcmp()`. `cs_blockCopy()` copies `count` bytes, and the blocks must not overlap. `cs_blockFill()` sets `count` bytes to `character`, and `cs_blockZero()` sets them to zero. `cs_blockCmp()` compares `count` bytes and returns a number that is negative, zero or positive, which is suitable for sorting.

```c
char a[4],b[4];
cs_blockFill(a,'x',4);
cs_blockCopy(b,a,4);
printf("%d ",cs_blockCmp(a,b,4));
cs_blockZero(b,4);
printf("%d\n",cs_blockCmp(a,b,4)>0);
```

See also: memcpy(3), memset(3), memcmp(3)

### `sizeat`

Size of the object a pointer type points to.

```c
sizeat(type);
```

`sizeat()` gives `sizeof()` the object that a pointer type points to, computed at compile time. It is used by `SubClassOk()`.

**Returns.** The size in bytes.

```c
printf("%d %d\n",(int)sizeat(char *),(int)sizeat(double *));
```

See also: [`SubClassOk`](#subclassok), sizeof(3)

## Char

### `Char_Value`

Create a string object from a C string.

```c
Char Char_Value(const char *string);
```

Creates a new `Char` holding a copy of `string`. The result is an ordinary object: it has a class, a retain count of 1, and it can be passed to `printf()` as a char pointer.

**Returns.** A new `Char` that the caller must release with `freeO()`.

```c
cleanO Char s=Char_Value("hello");
printf("%s %d\n",s,sizeO(s));
```

See also: [`Memory_free`](#memory_free-freeo), [`Array_Join`](#array_join)

### `Os`

Make a string constant object.

```c
Os("string");
```

`Os()` turns a string literal into an object that can be passed where an object is expected, for example to `Array_add()`. The constant is built at compile time. It is not allocated, so retaining it or releasing it does nothing, and it has a retain count of 0.

Plain C strings are not objects. Use `Os()` for literals, and `Char_Value()` to copy a string that is not a literal. The argument must be a string literal.

**Returns.** A string constant, of type `ConstChar`. `sizeO()` of the constant is the length of the string plus 1.

```c
Obj s=Os("abc");
printf("%d %d %d\n",sizeO(s),countO(s),cs_length(s));
```

See also: [`Char_F`](#char_f), [`Char_Value`](#char_value), [`Memory_count`](#memory_count-counto)

### `Char_F`

Create a string with printf formatting.

```c
Char Char_F(char *cs, ...);
```

`Char_F()` builds a new string from `cs` and the arguments that follow it, in the manner of `printf()`. The compiler checks the arguments against the format.

The result is limited to 4,095 characters. Longer output is cut off. Use `Char_Fmax()` for text that may be longer.

**Returns.** A new string. The caller must release it with `freeO()`.

```c
cleanO Char s=Char_F("%s is %d",cs_length("coda")?"coda":"",4);
printf("%s\n",s);
```

See also: [`Char_Fmax`](#char_fmax), [`Char_Value`](#char_value), [`Os`](#os), [`Msg_`](#msg_-log_)

### `Char_Fmax`

Create a long string with printf formatting.

```c
Char Char_Fmax(char *cs, ...);
```

`Char_Fmax()` builds a new string from `cs` and the arguments that follow it, like `Char_F()`, but without the limit of 4,095 characters. The compiler checks the arguments against the format.

The result is limited to 16,777,214 characters, the longest string that fits in an object. Longer output is cut off.

**Returns.** A new string. The caller must release it with `freeO()`.

**Errors.** If `vsnprintf()` reports an error, such as a wide character it cannot convert, the result is at most 4,095 characters of what it wrote, and it can be an empty string.

**Notes.** Output over 4,095 characters is formatted twice, so the arguments must not change while the call runs.

```c
cleanC char *text=allocC(6000);
memset(text,'a',5999);
cleanO Char cut=Char_F("%s",text);
cleanO Char all=Char_Fmax("%s",text);
printf("%d %d\n",cs_length(cut),cs_length(all));
```

See also: [`Char_F`](#char_f), [`Char_Value`](#char_value), [`Array_Join`](#array_join), [`Memory_alocO`](#memory_aloco-aloco-memory_aloco_max)

### `ToContainer`

Make a string that shows the contents of a container.

```c
Char ToContainer(Obj container);
```

`ToContainer()` is a diagnostic function that returns a string showing the contents of `container`, which may be an Array, a Dictionary or another object. It is meant for debugging. The string can become very long for a large container.

A container that holds itself, directly or through other containers, is shown as `<cycle>` where it repeats. Nesting deeper than 16 levels is shown as `?full?`. If the text for one container would pass the object size limit, it is replaced by `?ToContainer-Overflow?` (or `?Dict-ToStringSub-Overflow?` for one dictionary entry).

**Returns.** A new string. The caller must release it with `freeO()`. Some results are string constants, which `freeO()` ignores.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("x"));
Array_add(a,Os("y"));
cleanO Char s=ToContainer(a);
printf("%s\n",s);
```

See also: [`Array_Join`](#array_join), [`Dictionary_Diag`](#dictionary_diag)

## Classes

### `obj_`, `super_`

Call a virtual function.

```c
obj_(SEL, object, ...);
super_(SEL, object, ...);
```

`obj_()` calls the virtual function `SEL` on `object`. `SEL` is the name of a signature declared with OSig$(), and a class implements it with method$(). The call goes to the implementation in the class of `object`, or else in its nearest superclass that has one. The remaining arguments are passed on, and the value of the call is the value the function returns.

`super_()` is used inside a method to call the version of the same function in the superclass of the class being defined. It is for an override that wants to extend its parent's behavior rather than replace it. The class being defined is the one named by the current `class` macro, so `super_()` works only between the #define class and #undef class lines of that class.

`OResponds()` is a macro that takes the same `object` and `SEL`. It returns the function pointer if `object` implements `SEL`, or `NULL` if it does not, and never aborts.

**Returns.** What the virtual function returns, with the type it was declared to return.

**Errors.** The program aborts with a message naming the class and the function if the object, or for `super_()` its superclasses, do not implement `SEL`. An `object` of `NULL` is treated as an object of class `Void`.

**Notes.** The signature must be declared before the first use of `SEL`. A virtual function receives the object as its first argument, typed as the class that implements it, which for a subclass object may be an inner part of the whole object.

```c
#include <coda-c.h>
typedef void OSig$(greet,char* name);

#define class Animal
CodaClassZerosC();
CodaClass(Animal,char,Root);
method$(void,greet,char* name) { printf("Hello, %s\n",name); }
#undef class

struct Dog_ { huge unused[2]; };
#define class Dog
CodaClassZerosC();
CodaClass(Dog,struct Dog_,Animal);
method$(void,greet,char* name) { super_(greet,self,name); printf("Woof\n"); }
SubClassOk();
#undef class

int main(void) {
	cleanO Obj a=newO(Animal);
	cleanO Obj d=newO(Dog);
	obj_(greet,a,"Ann");
	obj_(greet,d,"Bob");
	printf("%d %d\n",OResponds(d,greet)!=0,OResponds(a,Info)!=0);
	}
```

See also: [`OResponds`](#oresponds-ohassuper), [`ORespond3`](#orespond3), [`isa_`](#isa_-oisaclass), [`SubClassOk`](#subclassok)

### `isa_`, `OisaClass`

Test whether an object is of a class or inherits from it.

```c
isa_(object, Class);
OisaClass(object, classobject);
```

`isa_()` is true if the class of `object` is `Class`, or if `Class` is one of its superclasses at any depth. `Class` is the bare name of the class, as in `newO()`. `OisaClass()` does the same with the class object that `OClass()` gives, for when the class is known only at run time.

It tests the class an object was created with. It does not look at which virtual functions the object implements. Use `OResponds()` for that.

**Returns.** True or false. It never aborts.

```c
#include <coda-c.h>
#define class Animal
CodaClassZerosC();
CodaClass(Animal,char,Root);
#undef class
struct Dog_ { huge unused[2]; };
#define class Dog
CodaClassZerosC();
CodaClass(Dog,struct Dog_,Animal);
SubClassOk();
#undef class
int main(void) {
	cleanO Obj a=newO(Animal);
	cleanO Obj d=newO(Dog);
	printf("%d %d %d %d\n",isa_(d,Animal),isa_(d,Dog),isa_(a,Dog),isa_(Os("x"),Char));
	}
```

See also: [`obj_`](#obj_-super_), [`SubClassOk`](#subclassok)

### `SubClassOk`

Check at compile time that a subclass is laid out correctly.

```c
SubClassOk();
```

`SubClassOk()` is written once at the end of a subclass definition, after its `CodaClass()` line and before #undef class. It is a static assertion that the storage of the subclass is a multiple of 2*sizeof(void *), 16 bytes on a 64-bit system, which is the alignment that `malloc()` gives there. Each part of an object has a 16 byte header, and the next part starts right behind the one in front of it. When every subclass passes the check, every part is aligned as if `malloc()` had returned it, so it can hold any standard type.

The check is optional. Many CPUs allow misaligned access, and a subclass of another size works there without it. Stricter ones may fault, and so may a base class with a field that needs 16 bytes, such as a SIMD vector, on any CPU.

On a 32-bit system the check is for 8 bytes. Passing it does not give 8 byte alignment there, because the header in front of each part is 12 bytes, and padding does not help. See the section on 32-bit systems in docs/LIMITS.md.

A class that is only a base, with no subclass of its own in front of it, may have any storage size, so `SubClassOk()` is not needed there. Do not use it in a transparent subclass: that has no storage of its own to check.

**Errors.** The compile fails with the message "subclass storage is not a multiple of malloc's alignment, pad it" if the storage size is wrong. Add an unused field to the storage struct to bring it to a multiple of 16 bytes. Before this check was tightened, a multiple of 8 passed, so a subclass that holds a single pointer, `huge` or double now needs padding.

**Notes.** Array, CArray, Dictionary and CDictionary must not be subclassed, transparently or with storage. A transparent subclass replaces the class record that holds their element hooks, so its elements are not retained and the container keeps dangling pointers. A subclass with storage puts its own part in front of the container's, so the container functions are handed the wrong part. Wrap the container in a class of your own instead.

```c
#include <coda-c.h>
#define class Base
CodaClassZerosC();
CodaClass(Base,char,Root);   // a base class may have any size
#undef class
struct Sub_ { huge n,unused; };         // padded to 16 bytes, so the check passes
#define class Sub
CodaClassZerosC();
CodaClass(Sub,struct Sub_,Base);
SubClassOk();
#undef class
int main(void) {
	cleanO Obj s=newO(Sub);
	printf("%d\n",sizeO(s));
	}
```

See also: [`obj_`](#obj_-super_), [`isa_`](#isa_-oisaclass)

### `OResponds`, `OHasSuper`

Test whether an object implements a virtual function.

```c
OResponds(object, SEL);
OHasSuper(object, SEL);
```

`OResponds()` returns the function pointer if the class of `object`, or one of its superclasses, implements the virtual function `SEL`, and `NULL` if it does not. It never aborts, so it is the way to test before calling `obj_()`.

`OHasSuper()` asks the same about the superclasses of the class being defined, which is whether `super_()` would find a function. It works only where the class macro is defined, between #define class and #undef class.

**Returns.** The function pointer, or `NULL`.

```c
#include <coda-c.h>
typedef void OSig$(greet,char* name);
#define class Animal
CodaClassZerosC();
CodaClass(Animal,char,Root);
method$(void,greet,char* name) { printf("Hello, %s\n",name); }
#undef class
struct Dog_ { huge unused[2]; };
#define class Dog
CodaClassZerosC();
CodaClass(Dog,struct Dog_,Animal);
method$(void,greet,char* name) { printf("super: %d\n",OHasSuper(self,greet)!=0); }
SubClassOk();
#undef class
int main(void) {
	cleanO Obj a=newO(Animal);
	cleanO Obj d=newO(Dog);
	printf("%d %d\n",OResponds(a,greet)!=0,OResponds(a,xmlTag)!=0);
	obj_(greet,d,"x");
	}
```

See also: [`obj_`](#obj_-super_), [`ORespond3`](#orespond3), [`isa_`](#isa_-oisaclass)

### `ORespond3`

Find a virtual function and the object part it belongs to.

```c
void * ORespond3(Obj obj, char *sel, Obj *spindle, int noDie, CodaCLASS *superOf);
```

`ORespond3()` is the function behind `obj_()`, `super_()`, `OResponds()` and `OHasSuper()`. It looks for the function registered for the signature `sel`, starting at the class of `obj`, and moves up the superclasses. If `superOf` is not `NULL` the search starts above that class.

If `spindle` is not `NULL` it receives the address of the part of the object that matches the class that implements the function, which is the first argument the function must be given. If `noDie` is 0 and `spindle` is not `NULL`, the program aborts when no function is found. If `noDie` is 2 the object address is returned instead of the function.

**Returns.** The function pointer, or `NULL` if there is none and the program did not abort.

**Errors.** The program aborts with a message that names the class and the function if no implementation is found, `spindle` is not `NULL` and `noDie` is 0.

**Notes.** Programs normally use `obj_()`, `super_()` and `OResponds()` instead of calling this function.

A signature is matched by its registered constant, not by the text of its name. To call a function by name at run time, for example one from a plugin, get the constant with `Signature_fromString()` and pass that as `sel`. An ordinary string with the same text does not match.

See also: [`OResponds`](#oresponds-ohassuper), [`obj_`](#obj_-super_), [`Signature_register`](#signature_register), [`Signature_fromString`](#signature_fromstring)

## Dictionary

### `Dictionary_setKey`, `Dict_set`

Set the value of a key.

```c
void Dictionary_setKey(Dictionary self, char *key, Obj obj);
void Dict_set(Dictionary self, char *key, Obj obj);
```

Sets `key` to `obj` in `self`. The key string is copied, and the dictionary keeps its own reference to `obj`, so the caller still owns its reference and must release it. Use `Dictionary_takeKey()` to hand the caller's reference over instead.

If the key already exists its old value is released and replaced. A `NULL` `obj` removes the key. `Dict_set()` is a macro for `Dictionary_setKey()`.

**Notes.** Array, CArray, Dictionary and CDictionary must not be subclassed, transparently or with storage. A transparent subclass replaces the class record that holds their element hooks, so its elements are not retained and the container keeps dangling pointers. A subclass with storage puts its own part in front of the container's, so the container functions are handed the wrong part. Wrap the container in a class of your own instead.

```c
cleanO Dictionary d=newO(Dictionary);
cleanO Char v=Char_Value("red");
Dictionary_setKey(d,"color",v);
Dictionary_setKey(d,"color",Os("blue"));      /* replaces, and releases "red" */
printf("%s %d %d\n",(char *)Dictionary_subKey(d,"color"),Dictionary_count(d),countO(v));
```

See also: [`Dictionary_takeKey`](#dictionary_takekey-dict_take), [`Dictionary_subKey`](#dictionary_subkey-dict_sub), [`Dictionary_removeKey`](#dictionary_removekey)

### `Dictionary_takeKey`, `Dict_take`

Give an object to a dictionary under a key.

```c
void Dictionary_takeKey(Dictionary self, char *key, Obj obj);
void Dict_take(Dictionary self, char *key, Obj obj);
```

As `Dictionary_setKey()`, but the dictionary takes over the caller's reference to `obj`, so the caller must not release it. It is the usual way to store a newly created object. `Dict_take()` is a macro for `Dictionary_takeKey()`.

A `CDictionary` never retains or releases its values. It only stores the pointer, which need not be an object, and the caller still has to release the object.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_takeKey(d,"name",Char_Value("Ada"));
Obj v=Dictionary_subKey(d,"name");
printf("%s %d\n",(char *)v,countO(v));
```

See also: [`Dictionary_setKey`](#dictionary_setkey-dict_set), [`Char_Value`](#char_value)

### `Dictionary_subKey`, `Dict_sub`

Get the value of a key.

```c
Obj Dictionary_subKey(Dictionary self, char *key);
Obj Dict_sub(Dictionary self, char *key);
```

Looks up `key` in `self`. The caller does not own the result; `keepO()` it to keep it past the life of the dictionary or the next change to that key. `Dict_sub()` is a macro for `Dictionary_subKey()`.

**Returns.** The value, or `NULL` if the key is not present or `key` is `NULL`.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("one"));
printf("%s %s\n",(char *)Dictionary_subKey(d,"a"),Dictionary_subKey(d,"b")?"set":"NULL");
```

See also: [`Dictionary_setKey`](#dictionary_setkey-dict_set), [`Dictionary_removeKey`](#dictionary_removekey)

### `Dictionary_removeKey`

Remove a key from a dictionary.

```c
bool Dictionary_removeKey(Dictionary self, char *key);
```

Removes `key` from `self` and releases its value.

**Returns.** true if the key was present, false if it was not.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("x"));
int first=Dictionary_removeKey(d,"a");
int second=Dictionary_removeKey(d,"a");
printf("%d %d %d\n",first,second,Dictionary_count(d));
```

See also: [`Dictionary_removeObject`](#dictionary_removeobject), [`Dictionary_setKey`](#dictionary_setkey-dict_set)

### `Dictionary_removeObject`

Remove every key that holds a given object.

```c
int Dictionary_removeObject(Dictionary self, Obj obj);
```

Removes every key of `self` whose value is `obj`, compared by address, and releases those values.

**Returns.** The number of keys removed.

```c
cleanO Dictionary d=newO(Dictionary);
cleanO Char v=Char_Value("same");
Dictionary_setKey(d,"a",v);
Dictionary_setKey(d,"b",v);
Dictionary_setKey(d,"c",Os("other"));
int removed=Dictionary_removeObject(d,v);
printf("%d %d\n",removed,Dictionary_count(d));
```

See also: [`Dictionary_removeKey`](#dictionary_removekey)

### `Dictionary_get_count`, `Dictionary_count`

Number of keys in a dictionary.

```c
int Dictionary_get_count(Dictionary self);
int Dictionary_count(Dictionary self);
```

Returns how many keys `self` holds. `Dictionary_count()` is a macro for `Dictionary_get_count()`.

**Returns.** The number of keys, or 0 if `self` is `NULL`.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("x"));
printf("%d %d\n",Dictionary_count(d),Dictionary_count(NULL));
```

See also: [`Dictionary_setKey`](#dictionary_setkey-dict_set)

### `Dictionary_AllKeysC`

List the keys of a dictionary, in plain memory.

```c
Pointer Dictionary_AllKeysC(Dictionary self);
```

Returns the keys of `self` as an array of string pointers, in the order they were added, followed by a `NULL` pointer. The array is plain memory from `allocC()`, not an object, so the object size limit does not apply and it can list a dictionary of any size. The caller owns the array. Declare the variable with cleanC, or release it with `freeC()`. The strings belong to the dictionary: do not free them. They are valid until the key is removed or the dictionary changes.

**Returns.** A new array, or `NULL` if the dictionary is empty or `self` is `NULL`. `Dictionary_count()` gives the number of keys. If you add or remove keys while using the array, read the count first, so that it still matches the array.

**Errors.** The program aborts if the memory cannot be allocated, so `NULL` always means that there are no keys.

**Notes.** Do not pass the array to `freeO()`, cleanO or `Pointer_count()`, which need an object.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"first",Os("1"));
Dictionary_setKey(d,"second",Os("2"));
cleanC Pointer keys=Dictionary_AllKeysC(d);
int nel=Dictionary_count(d);
for(int j=0;j<nel;++j) printf("%s\n",(char *)keys[j]);
```

See also: [`cleanC`](#cleanc-clean_c), [`freeC`](#freec), [`Dictionary_get_count`](#dictionary_get_count-dictionary_count), [`Dictionary_scan`](#dictionary_scan)

### `Dictionary_AllKeys`

Deprecated, use Dictionary_AllKeysC.

```c
Pointer Dictionary_AllKeys(Dictionary self);
```

Deprecated. Use `Dictionary_AllKeysC()`, which has no limit on the number of keys. To change a call, replace cleanO with cleanC (or `freeO()` with `freeC()`) and `Pointer_count()` on the list with `Dictionary_count()` on the dictionary. Returns the keys of `self` as an array of string pointers, in the order they were added. The strings belong to the dictionary and are valid until the key is removed or the dictionary changes.

**Returns.** A new `Pointer` that the caller must release with `freeO()`, or `NULL` if the dictionary is empty.

**Errors.** The list is one object, so it holds at most Memory_alocO_max()/sizeof(void *) keys: 2,097,151 on a 64-bit system. The program aborts if the dictionary has more.

**Notes.** AllKeys is no longer a virtual function: since 4.4, obj_(AllKeys,dict) and sig_AllKeys do not exist.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"first",Os("1"));
Dictionary_setKey(d,"second",Os("2"));
cleanO Pointer keys=Dictionary_AllKeys(d);
char **k=(char **)keys;
printf("%s %s\n",k[0],k[1]);
```

See also: [`Dictionary_AllKeysC`](#dictionary_allkeysc), [`Dictionary_scan`](#dictionary_scan), [`Dictionary_get_count`](#dictionary_get_count-dictionary_count)

### `Dictionary_scan`

Start walking the entries of a dictionary.

```c
Keyword Dictionary_scan(Dictionary dict);
```

Returns the newest entry of `dict`. Together with `Dictionary_next()` it walks all entries from newest to oldest. Each entry is a `Keyword` with the members word (the key) and item (the value). Use them only to read, and do not add or remove keys while walking.

**Returns.** The newest entry, or `NULL` if the dictionary is empty. The order is the same whether or not the dictionary has built a hash index.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("1"));
Dictionary_setKey(d,"b",Os("2"));
for(Keyword k=Dictionary_scan(d);k;k=Dictionary_next(k))
    printf("%s=%s ",k->word,(char *)k->item);
printf("\n");
```

See also: [`Dictionary_next`](#dictionary_next), [`Dictionary_keywordSub`](#dictionary_keywordsub), [`Dictionary_AllKeysC`](#dictionary_allkeysc)

### `Dictionary_next`

The next entry in a dictionary walk.

```c
Keyword Dictionary_next(Keyword element);
```

Returns the entry that follows `element`, which came from `Dictionary_scan()` or an earlier call to `Dictionary_next()`.

**Returns.** The next, older entry, or `NULL` after the last one.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("1"));
Keyword k=Dictionary_scan(d);
printf("%s %s\n",k->word,Dictionary_next(k)?"set":"NULL");
```

See also: [`Dictionary_scan`](#dictionary_scan)

### `Dictionary_keywordSub`

Get an entry of a dictionary by position.

```c
Keyword Dictionary_keywordSub(Dictionary dict, int index);
```

Returns the {index}th entry in scan order, counting from 0 at the newest. Finding it takes time proportional to `index`, so use `Dictionary_scan()` to visit every entry.

**Returns.** The entry, or `NULL` if `index` is out of range.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("1"));
Dictionary_setKey(d,"b",Os("2"));
printf("%s %s %s\n",Dictionary_keywordSub(d,0)->word,Dictionary_keywordSub(d,1)->word,Dictionary_keywordSub(d,2)?"set":"NULL");
```

See also: [`Dictionary_scan`](#dictionary_scan)

### `Dictionary_set_name`

Give a dictionary a name for diagnostics.

```c
void Dictionary_set_name(Dictionary self, char* name);
```

Sets an optional name for `self`, which appears in messages and in `Dictionary_Diag()`. The name is copied. A `NULL` or empty `name` clears it.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_set_name(d,"settings");
cleanO Char n=keepO(Dictionary_get_name(d));
printf("%s\n",n);
```

See also: [`Dictionary_get_name`](#dictionary_get_name-dictionary_name), [`Dictionary_Diag`](#dictionary_diag)

### `Dictionary_get_name`, `Dictionary_name`

The name of a dictionary.

```c
Char Dictionary_get_name(Dictionary self);
Char Dictionary_name(Dictionary self);
```

Returns the name set with `Dictionary_set_name()`. `Dictionary_name()` is a macro for `Dictionary_get_name()`.

**Returns.** The name, which belongs to the dictionary, or `NULL` if it has none.

```c
cleanO Dictionary d=newO(Dictionary);
printf("%s\n",Dictionary_name(d)?"set":"NULL");
```

See also: [`Dictionary_set_name`](#dictionary_set_name)

### `Dictionary_auto`

Build a hash index if the dictionary is large enough.

```c
void Dictionary_auto(Dictionary dict);
```

A dictionary starts as a list and builds a hash index by itself when it reaches 32 keys. `Dictionary_auto()` performs that check on `dict` now. You rarely need to call it.

```c
cleanO Dictionary d=newO(Dictionary);
for(int j=0;j<40;++j) { char k[16]; snprintf(k,sizeof(k),"k%d",j); Dictionary_setKey(d,k,Os("x")); }
Dictionary_auto(d);
printf("%s\n",(char *)Dictionary_subKey(d,"k39"));
```

See also: [`Dictionary_autoDisable`](#dictionary_autodisable), [`Dictionary_hash_default`](#dictionary_hash_default)

### `Dictionary_autoDisable`

Stop or allow the automatic switch to hashing.

```c
int4 Dictionary_autoDisable(Dictionary dict, bool disable);
```

Stops `dict` from building a hash index by itself when `disable` is true, and allows it again when `disable` is false. A dictionary kept as a list is correct but slower for large key counts.

**Returns.** The key count at which the index is built automatically, 32.

```c
cleanO Dictionary d=newO(Dictionary);
printf("%d\n",Dictionary_autoDisable(d,true));
```

See also: [`Dictionary_auto`](#dictionary_auto), [`Dictionary_hash`](#dictionary_hash)

### `Dictionary_hash`

Hash a dictionary with your own hash function.

```c
void Dictionary_hash(Dictionary dict, uint32_t (*hasher)(const char *string));
```

Builds a hash index for `dict` now, using `hasher` to hash key strings. The hasher must return the same value for equal strings. Keys that hash to the same value are handled correctly, only slower. A `NULL` `hasher` drops the index and returns to a plain list; combine it with `Dictionary_autoDisable()` to keep it off.

**Notes.** The default hash has a seed that is different in each run (see `Dictionary_hash_default()`). A hasher of your own without one lets keys from untrusted input be chosen to collide. Once a hasher is set, automatic hashing leaves it alone.

```c
static uint32_t sum(const char *s) { uint32_t h=0; while(*s) h+=(unsigned char)*s++; return h; }
int main(void) {
    cleanO Dictionary d=newO(Dictionary);
    for(int j=0;j<40;++j) { char k[16]; snprintf(k,sizeof(k),"k%d",j); Dictionary_setKey(d,k,Os("x")); }
    Dictionary_hash(d,sum);
    printf("%s %d\n",(char *)Dictionary_subKey(d,"k7"),Dictionary_count(d));
    return 0;
    }
```

See also: [`Dictionary_hash_default`](#dictionary_hash_default), [`Dictionary_autoDisable`](#dictionary_autodisable)

### `Dictionary_hash_default`

Hash a dictionary with the built-in hash function.

```c
void Dictionary_hash_default(Dictionary dict);
```

Builds a hash index for `dict` now, using the library's default hash. The default is FNV-1a followed by a final mixing step. A seed chosen once per run, before main, picks its multiplier, so the keys that collide differ from run to run.

**Notes.** The seed comes from the time, the processor clock and two memory addresses. This makes a file of keys prepared to collide harmless in ordinary cases, but it is not cryptographic protection. Someone who can probe a running program many times might work the seed out, and some specially made keys of 512 or more characters collide under every seed. The time grows with the square of the number of keys: in testing, 16,384 such keys, a 118 MB file, took 6.4 seconds to load. Where that matters, pass a keyed hash function of your own to `Dictionary_hash()`. Call it once after creating the dictionary; automatic hashing keeps a hasher that is already set.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("1"));
Dictionary_hash_default(d);
printf("%s\n",(char *)Dictionary_subKey(d,"a"));
```

See also: [`Dictionary_hash`](#dictionary_hash), [`Dictionary_auto`](#dictionary_auto)

### `Dictionary_Diag`

Describe the internal state of a dictionary.

```c
Char Dictionary_Diag(Dictionary dict);
```

Returns a text description of `dict`: its name, key count and hash index statistics, including the longest probe chain. It is meant for tests and tuning.

**Returns.** A new `Char` that the caller must release with `freeO()`.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("1"));
cleanO Char info=Dictionary_Diag(d);
printf("%d\n",info!=NULL && strlen(info)>0);
```

See also: [`Dictionary_set_name`](#dictionary_set_name)

### `Dictionary_keywordFromWord`

Get the Keyword from the word it holds.

```c
Dictionary_keywordFromWord(word);
```

`Dictionary_keywordFromWord()` returns a Keyword pointer for the string `word`, which must be the word member of a Keyword returned by `Dictionary_scan()` or `Dictionary_next()`.

The result is a raw pointer into the dictionary. It can be used to read the contents, and must not be used after the dictionary changes. It is not an object to keep or free.

**Returns.** A Keyword pointer.

See also: [`Dictionary_scan`](#dictionary_scan), [`Dictionary_next`](#dictionary_next), [`Dictionary_AllKeysC`](#dictionary_allkeysc)

## Keyword

### `Keyword_Value`

Create a standalone keyword object.

```c
Keyword Keyword_Value(char *word, Obj item);
```

Creates a `Keyword` holding a copy of `word` and a reference to `item`. The keyword keeps its own reference, so the caller still owns its reference to `item`.

**Returns.** A new `Keyword` that the caller must release with `freeO()`. Releasing it releases the item.

**Errors.** The program aborts if `word` is longer than 16,777,206 characters (on 64-bit systems), because the keyword would not fit in one object.

```c
cleanO Keyword k=Keyword_Value("size",Os("big"));
printf("%s=%s\n",k->word,(char *)Keyword_get_item(k));
```

See also: [`Keyword_TakeItem`](#keyword_takeitem), [`Keyword_get_item`](#keyword_get_item-keyword_item)

### `Keyword_TakeItem`

Create a keyword object that takes over an item.

```c
Keyword Keyword_TakeItem(char *word, Obj item);
```

As `Keyword_Value()`, but the keyword takes over the caller's reference to `item`, so the caller must not release it.

**Returns.** A new `Keyword` that the caller must release with `freeO()`.

```c
cleanO Keyword k=Keyword_TakeItem("name",Char_Value("Ada"));
printf("%s %d\n",(char *)Keyword_get_item(k),countO(Keyword_get_item(k)));
```

See also: [`Keyword_Value`](#keyword_value)

### `Keyword_set_item`

Set the item of a keyword.

```c
void Keyword_set_item(Keyword self, Obj object);
```

Replaces the item of `self` with `object`. The keyword keeps its own reference to the new item and releases the old one.

```c
cleanO Keyword k=Keyword_Value("a",Os("old"));
Keyword_set_item(k,Os("new"));
printf("%s\n",(char *)Keyword_get_item(k));
```

See also: [`Keyword_get_item`](#keyword_get_item-keyword_item), [`Keyword_Value`](#keyword_value)

### `Keyword_get_item`, `Keyword_item`

The item of a keyword.

```c
Obj Keyword_get_item(Keyword self);
Obj Keyword_item(Keyword self);
```

Returns the item of `self`. The caller does not own the result. `Keyword_item()` is a macro for `Keyword_get_item()`.

```c
cleanO Keyword k=Keyword_Value("a",Os("v"));
printf("%s\n",(char *)Keyword_item(k));
```

See also: [`Keyword_set_item`](#keyword_set_item)

## Memory

### `Memory_alocO`, `alocO`, `Memory_alocO_max`

Create a zeroed object of a given size with no class.

```c
Obj Memory_alocO(int size);
Obj alocO(int size);
huge Memory_alocO_max(void);
```

`Memory_alocO()` creates an object with `size` bytes of storage, filled with zeros. The object belongs to the class `Void` and has a retain count of 1. `alocO()` is a macro for it.

`Memory_alocO_max()` returns the largest size of one object, 16,777,215 bytes. The limit applies to `newO()` and `newOC()` as well.

For larger blocks, or memory that need not be an object, use `allocC()`.

**Returns.** The new object. The caller must release it with `freeO()`.

**Errors.** The program aborts with a message if `size` is negative or larger than `Memory_alocO_max()`, or if memory cannot be allocated.

The size is an int. A larger value such as a size_t can wrap to a small one before the check, so compare a size that comes from outside the program with `Memory_alocO_max()` first.

```c
Obj o=alocO(5);
printf("%d %d\n",sizeO(o),((char *)o)[4]);
freeO(o);
```

See also: [`allocC`](#allocc), [`Memory_free`](#memory_free-freeo), [`Memory_size`](#memory_size-sizeo)

### `Memory_free`, `freeO`

Release a reference to an object.

```c
void Memory_free(Obj obj);
void freeO(Obj obj);
```

Gives up one reference to `obj`. When the last reference is released the object's destructor runs, its memory is zeroed and freed. `obj` may be `NULL`, a string constant made with `Os()`, or an object already at a retain count of 0, in which case nothing happens.

`freeO()` is a macro for `Memory_free()`. An object declared with cleanO is released at the end of its scope without a call.

**Errors.** Releasing an object more times than it was retained is a bug the library cannot always detect. Build with the sanitizers to find it.

```c
Array a=newO(Array);
Obj s=Char_Value("hello");
Array_add(a,s);        /* the array keeps its own reference */
freeO(s);              /* give up ours; the array still holds the string */
printf("%s\n",(char *)Array_sub(a,0));
freeO(a);              /* destroys the array, which releases the string */
```

See also: [`Memory_keep`](#memory_keep-keepo), [`Memory_alocO`](#memory_aloco-aloco-memory_aloco_max)

### `Memory_keep`, `keepO`

Add a reference to an object.

```c
Obj Memory_keep(Obj obj);
Obj keepO(Obj obj);
```

Adds one reference to `obj`, so that it stays alive until it has been released once more by `freeO()`. `obj` may be `NULL` or a string constant made with `Os()`, and both are returned unchanged.

**Returns.** `obj`, so a call can be used in an expression such as a return statement.

**Notes.** The retain count has 16 bits. After 65,535 references an object stops counting: it is never freed, and `keepO()` and `freeO()` leave it alone.

```c
Obj s=Char_Value("x");
Obj t=keepO(s);
printf("%d\n",countO(s));
freeO(t); freeO(s);
```

See also: [`Memory_free`](#memory_free-freeo)

### `Memory_size`, `sizeO`

Size in bytes of an object's storage.

```c
int4 Memory_size(Obj obj);
int4 sizeO(Obj obj);
```

Returns the number of bytes of storage `obj` has. For a string constant made with `Os()` it is the string length plus one.

**Returns.** The size in bytes, or 0 if `obj` is `NULL`.

```c
cleanO Char s=Char_Value("abc");
printf("%d %d\n",sizeO(s),sizeO(Os("abc")));
```

See also: [`Memory_alocO`](#memory_aloco-aloco-memory_aloco_max)

### `allocC`

Allocate zeroed plain memory.

```c
pointer allocC(size_t size);
```

Returns `size` bytes of zeroed memory from `calloc()`, with no object header and no retain count. Release it with `freeC()`. Use it for blocks larger than an object may be or that need not be an object.

**Errors.** The program aborts with a message if the memory cannot be allocated, so the result is never `NULL`.

```c
char *p=allocC(64);
printf("%d\n",p[63]);
freeC(p);
```

See also: [`freeC`](#freec), [`Memory_alocO`](#memory_aloco-aloco-memory_aloco_max), calloc(3)

### `freeC`

Release plain memory from allocC.

```c
void freeC(pointer address);
```

Releases memory obtained from `allocC()`. `address` may be `NULL`. Do not pass objects to it; use `freeO()` for those.

```c
freeC(NULL);
```

See also: [`allocC`](#allocc), free(3)

### `newO`, `newOC`

Create a new object of a class.

```c
newO(Class);
newOC(Class, count);
```

`newO()` creates a new object of `Class`, with its storage filled with zeros, and runs the class's constructor. `Class` is the bare class name. The new object has a retain count of 1.

`newOC()` creates an arrayed object holding `count` elements, or, for classes that keep their data in extra bytes of the object, `count` additional bytes. The element count of such an object is returned by the class's count function, for example `Pointer_count()`.

Both are macros that call `Memory_newO()` with the class object.

**Returns.** The new object. The caller must release it with `freeO()`, or declare it with cleanO.

**Errors.** The program aborts with a message if the object would be larger than `Memory_alocO_max()` bytes or if memory cannot be allocated.

The count is an int. A larger value such as a size_t can wrap to a small one before the check, so check a count that comes from outside the program against `Memory_alocO_max()` first.

```c
cleanO Array list=newO(Array);
cleanO Obj slots=newOC(Pointer,3);
printf("%d %d\n",Array_count(list),Pointer_count(slots));
```

See also: [`Memory_newO`](#memory_newo), [`Memory_free`](#memory_free-freeo), [`Memory_alocO`](#memory_aloco-aloco-memory_aloco_max), [`cleanO`](#cleano-memory_clean)

### `Memory_newO`

Create a new object of the same class as a template.

```c
Obj Memory_newO(Obj obj, int nel);
```

`Memory_newO()` creates a new object of the same class as `obj`, with `nel` elements, or `nel` additional bytes for classes that keep their data in extra bytes. The template is often a class object, such as one found in `Class_dictionary_unlocked()`. `newO()` and `newOC()` are macros that call it with the class object of a class name.

**Returns.** The new object, with a retain count of 1. The caller must release it with `freeO()`.

**Errors.** The program aborts with a message if the object would be larger than `Memory_alocO_max()` bytes or if memory cannot be allocated.

```c
cleanO Obj a=newO(Array);
cleanO Obj b=Memory_newO(a,1);
printf("%s %s\n",kindO(a),kindO(b));
```

See also: [`newO`](#newo-newoc), [`Memory_free`](#memory_free-freeo)

### `cleanO`, `Memory_clean`

Release an object variable when it goes out of scope.

```c
cleanO Type name = expression;
void Memory_clean(const void *vp);
```

cleanO is an attribute for an object variable. When the variable goes out of scope the compiler calls `Memory_clean()`, which calls `freeO()` on it, so the reference is released on every path out of the block, including return and break. The variable is also made const, so it cannot be changed before it is released.

`Memory_clean()` is the helper function the attribute uses. It is not normally called directly. Releasing a variable that holds `NULL` does nothing.

Variables are released in the reverse of the order in which they were declared. To keep an object past the end of the scope, call `keepO()` on it first.

**Notes.** Use cleanC for pointer variables from `allocC()`.

```c
huge before=Object_Counter;
{
	cleanO Array list=newO(Array);
	Array_add(list,Os("x"));
	printf("%d\n",Array_count(list));
}
printf("%d\n",(int)(Object_Counter-before));
```

See also: [`freeC`](#freec), [`cleanC`](#cleanc-clean_c), [`Memory_free`](#memory_free-freeo)

### `cleanC`, `clean_C`

Release a memory block when its variable goes out of scope.

```c
cleanC pointer name = expression;
void clean_C(const void *vp);
```

cleanC is an attribute for a pointer variable holding memory from `allocC()`. When the variable goes out of scope the compiler calls `clean_C()`, which calls `freeC()` on it. The variable is also made const, so it cannot be changed before it is released.

`clean_C()` is the helper function the attribute uses. It is not normally called directly.

```c
cleanC pointer buf=allocC(16);
strcpy(buf,"coda");
printf("%s\n",(char *)buf);
```

See also: [`allocC`](#allocc), [`freeC`](#freec), [`cleanO`](#cleano-memory_clean)

### `Memory_count`, `countO`

Get the retain count of an object.

```c
int4 Memory_count(Obj obj);
int4 countO(Obj obj);
```

`Memory_count()` returns the retain count of `obj`. A new object has a count of 1, `Memory_keep()` adds one and `Memory_free()` takes one away. `countO()` is a macro for it.

**Returns.** The retain count. A string constant made by `Os()` reports 0.

```c
cleanO Obj o=newO(Array);
printf("%d ",countO(o));
keepO(o);
printf("%d ",countO(o));
freeO(o);
printf("%d %d\n",countO(o),countO(Os("x")));
```

See also: [`Memory_keep`](#memory_keep-keepo), [`Memory_free`](#memory_free-freeo), [`Memory_size`](#memory_size-sizeo)

### `Memory_class`, `classO`, `kindO`

Get the class of an object.

```c
kindO(object);
CodaCLASS* Memory_class(Obj obj);
CodaCLASS* classO(Obj obj);
```

`Memory_class()` returns the class record of `obj`, or the record of the class `Void` if `obj` is `NULL`. `classO()` is a macro for it. `kindO()` is a macro that gives the name of the class as a string.

The returned pointer belongs to the library and must not be freed.

**Returns.** The class record, or for `kindO()` the class name.

```c
cleanO Obj a=newO(Array);
printf("%s %s\n",kindO(a),kindO(Os("x")));
```

See also: [`isa_`](#isa_-oisaclass), [`obj_`](#obj_-super_), [`Memory_count`](#memory_count-counto)

### `Class_instanceCount`

Count the live objects of a class.

```c
huge Class_instanceCount(CodaCLASS *clas);
```

`Class_instanceCount()` returns the number of live objects whose class chain includes the class `clas`, which is written &Isa_Class. A class that is a base of other classes counts their objects too. The count goes up when `newO()` builds an object and down when the last reference is released. If `clas` is `NULL` it gives the count for the class `Void`, the classless objects made by `alocO()`.

A count above zero means the class is still in use. Do not unload a shared library that defined a class while its count is above zero.

The count of a class is kept in its class record and is updated with atomic operations, so it can be read from any thread. In a program that creates objects in other threads the value is only a snapshot.

**Returns.** The number of live objects.

```c
huge n=Class_instanceCount(&Isa_Array);
Obj a=newO(Array);
Obj b=newO(Array);
printf("%lld ",(long long)(Class_instanceCount(&Isa_Array)-n));
freeO(a); freeO(b);
printf("%lld\n",(long long)(Class_instanceCount(&Isa_Array)-n));
```

See also: [`Memory_class`](#memory_class-classo-kindo), [`Memory_reclass`](#memory_reclass)

### `Memory_reclass`

Change the class record of an object.

```c
CodaCLASS* Memory_reclass(Obj obj, CodaCLASS *clas);
```

`Memory_reclass()` changes the class record of the part of `obj` that you pass to `clas` and returns the old record. It is an advanced tool and does not check that the new class fits the storage of the object. `Class_instanceCount()` is adjusted for the old and the new class.

The counts follow the chain that `Memory_free()` counts down, so a transparent class (one made with `CodaClassTransC()`, such as `ConstChar`, which sits on `Char`) is counted together with the class below it.

If `obj` is `NULL` or a string constant made by `Os()`, nothing is changed and the result is `NULL`.

**Returns.** The old class record, or `NULL`.

```c
#include <coda-c.h>
#define class Cat
CodaClassZerosC();
CodaClass(Cat,huge,Root);
#undef class
#define class Dog
CodaClassZerosC();
CodaClass(Dog,huge,Root);
#undef class
int main(void) {
	Obj o=newO(Cat);
	CodaCLASS *was=Memory_reclass(o,&Isa_Dog);
	printf("%d %s %lld %lld\n",was==&Isa_Cat,kindO(o),
		(long long)Class_instanceCount(&Isa_Cat),(long long)Class_instanceCount(&Isa_Dog));
	freeO(o);
	printf("%lld %lld\n",(long long)Class_instanceCount(&Isa_Cat),(long long)Class_instanceCount(&Isa_Dog));
	}
```

See also: [`Memory_class`](#memory_class-classo-kindo), [`Class_instanceCount`](#class_instancecount)

### `Memory_superObject`, `Memory_spindle`, `Memory_normalize`, `superO`, `spindleO`, `normalO`

Move between the parts of a subclassed object.

```c
superO(object);
spindleO(object, &Isa_Class);
normalO(object);
Obj Memory_superObject(Obj obj);
Obj Memory_spindle(Obj obj, CodaCLASS* newClass);
Obj Memory_normalize(Obj obj);
```

An object of a subclass is made of one part for each class in its chain, each with its own header. The address of a part is a spindle address. The address that `newO()` returns, for the most derived class, is the normal address.

`Memory_superObject()` returns the spindle address of the next part, that of the superclass, or `NULL` for the last part. `superO()` is a macro for it.

`Memory_spindle()` returns the spindle address of the part that belongs to the class `newClass`, which is written &Isa_Class, or `NULL` if the object has no such part. `spindleO()` is a macro for it.

`Memory_normalize()` converts any spindle address back to the normal address of the object. `normalO()` is a macro for it. A virtual function receives the spindle address of the class that implements it, so use this when you need the whole object.

**Returns.** An object address, or `NULL`.

```c
#include <coda-c.h>
#define class Animal
CodaClassZerosC();
CodaClass(Animal,char,Root);
#undef class
struct Dog_ { huge unused[2]; };
#define class Dog
CodaClassZerosC();
CodaClass(Dog,struct Dog_,Animal);
SubClassOk();
#undef class
int main(void) {
	cleanO Obj d=newO(Dog);
	Obj part=superO(d);
	printf("%d %d %d\n",part!=0,normalO(part)==d,spindleO(d,&Isa_Animal)==part);
	printf("%d\n",superO(part)==0);
	}
```

See also: [`obj_`](#obj_-super_), [`isa_`](#isa_-oisaclass), [`SubClassOk`](#subclassok)

### `Root_get_count`, `Pointer_count`, `Root_count`

Get the logical count of elements of an object.

```c
int Root_get_count(Root self);
int Pointer_count(Root self);
int Root_count(Root self);
```

`Root_get_count()` returns the element count of an object, or the number of additional bytes for classes that keep their data in extra bytes. It is the count function of the class `Root`, which most classes use. `Pointer_count()` and `Root_count()` are macros for it.

Classes such as Array and Dictionary have their own count functions, `Array_count()` and `Dictionary_count()`.

**Returns.** The count that was given to `newOC()`, or 1 for an object made with `newO()`.

```c
cleanO Obj p=newOC(Pointer,4);
cleanO Pointer one=Pointer_Value(Os("a"));
printf("%d %d\n",Pointer_count(p),Pointer_count(one));
```

See also: [`newO`](#newo-newoc), [`Pointer_NewBlock`](#pointer_newblock), [`Array_get_count`](#array_get_count-array_count)

### `setO`, `setO_take`

Assign an object to a variable with retain and release.

```c
setO(variable, object);
setO_take(variable, object);
```

`setO()` assigns `object` to `variable`. It retains `object`, releases the old value of `variable` and stores the new one, in that order, so assigning a variable to itself is safe. The assignment keeps the type checking of C.

`setO_take()` does the same without the retain. It is for a new object whose reference is handed over to the variable.

```c
cleanO Array a=newO(Array);
Array b=0;
setO(b,a);
printf("%d ",countO(a));
freeO(b);
printf("%d\n",countO(a));
Char name=0;
setO_take(name,Char_Value("Ada"));
setO_take(name,Char_Value("Bob"));
printf("%s\n",name);
freeO(name);
```

See also: [`Memory_keep`](#memory_keep-keepo), [`Memory_free`](#memory_free-freeo), [`cleanO`](#cleano-memory_clean)

### `Global_objectAddress`

Record the address of a global object variable.

```c
void Global_objectAddress(pointer address);
```

`Global_objectAddress()` records the address of a global variable that holds an object, so that `Global_objectsZero()` can release it. This is for leak testing. It calls Coda_C_Locker around the change when a locker is installed (see `Class_register()`). The address should be the address of the variable, as in &global_object.

```c
Char name=0;
name=Char_Value("coda");
Global_objectAddress(&name);
Global_objectsZero();
printf("%d\n",name==0);
```

See also: [`Global_objectsZero`](#global_objectszero)

### `Global_objectsZero`

Release and zero all recorded global objects.

```c
void Global_objectsZero(void);
```

`Global_objectsZero()` calls `freeO()` on every global object variable that was recorded, in reverse order, and sets each one to `NULL`. The library records its own registries, so calling this at the end of `main()` lets Object_Counter return to 0 and keeps leak checkers quiet.

It is meant for leak testing at the end of the program. It takes no lock, so call it only after every other thread has exited, and do not use the registries or the objects it released afterwards.

The destructors it runs must not call `Global_objectAddress()`. Recording a new global during the walk can move the list being walked, which is undefined behavior, and the new global would not be released.

```c
Char name=Char_Value("coda");
Global_objectAddress(&name);
Global_objectsZero();
printf("%d\n",name==0);
```

See also: [`Global_objectAddress`](#global_objectaddress)

## Messages

### `Msg_`, `Log_`

Send a message.

```c
Msg_(format, ...);
Log_(format, ...);
```

`Msg_()` builds a message like `printf()` and passes it to `Msg_Object()` as a terminal message. `Log_()` does the same as a log message. By default both write the message and a newline to the standard error output.

To send messages somewhere else, set Msg_hook to a function. It is called with the message and with a log value of 0 for `Msg_()` or 1 for `Log_()`. The message is released afterward, so the hook must not free it.

**Notes.** The message is made with `Char_F()`, so it is limited to 4,095 characters.

```c
static void hook(Char msg,int log) { printf("[%d] %s\n",log,msg); }
int main(void) {
	Msg_hook=hook;
	Msg_("hello %d",5);
	Log_("saved");
	}
```

See also: [`Msg_Object`](#msg_object), [`Die_`](#die_-quit_), [`Char_F`](#char_f)

### `Msg_Object`

Deliver a message for Msg_ and Log_.

```c
void Msg_Object(Char msg, int log);
```

`Msg_Object()` delivers the message `msg` to the function in Msg_hook, or writes it to the standard error output if the hook is `NULL`. `log` is 0 for a terminal message and 1 for a log message. It then releases `msg`, which is why the message must be a new string, such as the one `Char_F()` returns.

**Notes.** Programs normally call `Msg_()` or `Log_()` instead.

See also: [`Msg_`](#msg_-log_), [`Die_Object`](#die_object)

### `Die_`, `Quit_`

Send a message and end the program.

```c
Die_(format, ...);
Quit_(format, ...);
```

`Die_()` builds a message like `printf()`, adds the text "Die:" and the name of the calling function in front of it, and passes it to `Die_Object()` with trace set to 1. Use it for a program error. The program writes the message and calls `abort()`, so a debugger or a core file shows where it stopped.

`Quit_()` builds the message without the prefix and passes it to `Die_Object()` with trace set to 0. The program writes the message and calls exit(-1). Use it for an expected failure, such as a bad option.

To send the message somewhere else, set Die_hook to a function. It is called with the message and the trace value, before the program ends.

**Notes.** The message is limited to 4,095 characters. Neither macro returns.

See also: [`Die_Object`](#die_object), [`Msg_`](#msg_-log_), [`Char_F`](#char_f)

### `Die_Object`

Deliver a message and end the program.

```c
Obj Die_Object(Char msg, int trace);
```

`Die_Object()` delivers the message `msg` to the function in Die_hook, or writes it to the standard error output if the hook is `NULL`, and releases `msg`. If `trace` is 0 it calls exit(-1). Otherwise it calls `abort()`.

**Errors.** This function does not return.

**Notes.** Programs normally call `Die_()` or `Quit_()` instead.

See also: [`Die_`](#die_-quit_), [`Msg_Object`](#msg_object)

## Pointer

### `Pointer_Value`

Create a Pointer object with one value.

```c
Pointer Pointer_Value(pointer value);
```

`Pointer_Value()` creates an object of the class `Pointer` that holds the single pointer `value`. The pointer is not retained.

**Returns.** The new object. The caller must release it with `freeO()`.

```c
cleanO Pointer p=Pointer_Value(Os("x"));
printf("%d %s\n",Pointer_count(p),(char *)p[0]);
```

See also: [`Pointer_NewBlock`](#pointer_newblock), [`Pointer_length`](#pointer_length), [`Root_get_count`](#root_get_count-pointer_count-root_count)

### `Pointer_NewBlock`

Create a Pointer object from a block of pointers.

```c
Pointer Pointer_NewBlock(Pointer self, int count, pointer block);
```

`Pointer_NewBlock()` creates a `Pointer` object holding a copy of the `count` pointers of `block`. The pointers are not retained. `self` is ignored.

**Returns.** The new object, or `NULL` if `count` is not positive. The caller must release it with `freeO()`.

```c
pointer block[2]={Os("a"),Os("b")};
cleanO Pointer p=Pointer_NewBlock(0,2,block);
printf("%d %s\n",Pointer_count(p),(char *)p[1]);
```

See also: [`Pointer_Value`](#pointer_value), [`Array_NewBlock`](#array_newblock)

### `Pointer_length`

Count the pointers in a NULL terminated list.

```c
int Pointer_length(pointer address);
```

`Pointer_length()` counts the pointers of a list that ends with a `NULL` pointer, not counting the `NULL`.

**Returns.** The number of pointers, or 0 if `address` is `NULL`.

```c
char *list[]={"apple","grape","orange",0,"foo",0};
printf("%d\n",Pointer_length(list));
```

See also: [`Pointer_Value`](#pointer_value)

## Registry

### `Class_dictionary_unlocked`

Get the dictionary of registered classes.

```c
CDictionary Class_dictionary_unlocked(void);
```

`Class_dictionary_unlocked()` returns a dictionary of the class objects that have been registered, keyed by class name. The dictionary belongs to the library and is released by `Global_objectsZero()`.

The name says that the call does not use Coda_C_Locker. Read the dictionary only while no other thread is registering classes, or take your own lock around the read.

**Returns.** A dictionary. It is not to be freed by the caller.

```c
Dict cd=Class_dictionary_unlocked();
printf("%d %d\n",Dict_sub(cd,"Array")!=0,Dict_sub(cd,"Nothing")!=0);
```

See also: [`Class_register`](#class_register), [`Signature_dictionary_unlocked`](#signature_dictionary_unlocked)

### `Class_register`

Record a class object.

```c
void Class_register(Obj obj);
```

`Class_register()` stores a class object in `Class_dictionary_unlocked()`. The `CodaClass()` macro calls it, so programs do not normally need to. It calls Coda_C_Locker around the change when a locker is installed.

Coda_C_Locker is a pointer to a function that takes a bool: the library calls it with true before it changes or reads a registry and with false afterwards. It is declared in the header as extern void (*Coda_C_Locker)(bool lockit) and is 0 by default, so there is no locking and no cost. `Class_register()`, `Signature_register()`, `Signature_fromString()`, `codac_sig()`, `Version_register()` and `codac_versions()` use it. Set it to a function that locks and unlocks a mutex of your own, once, before other threads start or any plugin is loaded. The library never calls the hook from inside a locked region, so a plain non-recursive mutex is enough. Do not change the pointer while other threads may be registering.

Classes that register in constructors before `main()` need no lock, because nothing else is running yet. The hook matters when a program loads plugins with `dlopen()` or registers classes after it has started threads. It protects registration only. Arrays, dictionaries and the dictionaries returned by `Class_dictionary_unlocked()` and its relatives have no locks.

`Class_unregister()` removes a class again. A shared library that defined a class must not be unloaded until it has done that, because the dictionary would keep pointing into it.

See also: [`Class_unregister`](#class_unregister), [`Class_dictionary_unlocked`](#class_dictionary_unlocked), [`Signature_register`](#signature_register)

### `Class_unregister`

Remove a class so that its library can be unloaded.

```c
int Class_unregister(CodaCLASS *clas);
```

`Class_unregister()` removes the class `clas`, which is written &Isa_Class, from `Class_dictionary_unlocked()`, frees its table of virtual functions and its properties dictionary, and returns 0. After that the class must not be used again, so do it only when its library is about to be unloaded.

It refuses and changes nothing when the class cannot go yet. It returns CodaUnreg_Busy (1) if `Class_instanceCount()` is above zero, which includes objects of subclasses, CodaUnreg_Subclassed (2) if a registered class derives from it, and CodaUnreg_NotFound (3) if `clas` is `NULL` or is not the class registered under its name.

The registry holds one class for each name. If two libraries define a class with the same name, the one loaded last replaces the first. The call then returns CodaUnreg_NotFound for the first class, even while objects of it are alive, and its library must stay loaded. Give each class a name that no other library uses.

The call uses Coda_C_Locker. It cannot stop another thread from creating an object of the class while it runs, so make sure no thread is using the class. Signatures are not removed, because the library cannot tell which ones the class defined. Remove each signature that the library defined with `Signature_unregister()`. Version strings that the library registered with `Version_register()` point into it too: remove each with Dict_set(Version_dictionary_unlocked(),key,0).

Methods that the library added to classes it did not define, such as a host class, are not seen by `Class_unregister()` or `Signature_unregister()`. The library must track each of them itself and remove it before it is unloaded, with codac_sig(Class_Host,sig,0), while that class is quiet.

**Returns.** 0 on success, otherwise CodaUnreg_Busy, CodaUnreg_Subclassed or CodaUnreg_NotFound.

```c
#include <coda-c.h>
typedef int OSig$(ping);
#define class Animal
CodaClassZerosC();
CodaClass(Animal,huge,Root);
method$(int,ping) { return 7; (void)self; }
#undef class
struct Cat_ { huge unused[2]; };
#define class Cat
CodaClassZerosC();
CodaClass(Cat,struct Cat_,Animal);
SubClassOk();
#undef class
int main(void) {
	Cat c=newO(Cat);
	printf("%d ",Class_unregister(&Isa_Cat));
	freeO(c);
	printf("%d ",Class_unregister(&Isa_Animal));
	printf("%d ",Class_unregister(&Isa_Cat));
	printf("%d ",Class_unregister(&Isa_Animal));
	printf("%d\n",Dict_sub(Class_dictionary_unlocked(),"Animal")!=0);
	}
```

See also: [`Class_register`](#class_register), [`Signature_unregister`](#signature_unregister), [`Class_instanceCount`](#class_instancecount)

### `Signature_unregister`

Remove a signature name.

```c
int Signature_unregister(char *name);
```

`Signature_unregister()` removes the signature named `name` from `Signature_dictionary_unlocked()`. A plugin calls it for each signature that it defined, after `Class_unregister()`, so that its library can be unloaded. Never call it for a signature that another library defined.

It refuses and changes nothing if any registered class still has a function for the signature, so a signature that a class from another library implements, such as get_count, stays. It uses Coda_C_Locker. A class that was replaced in the registry by another with the same name is not checked.

**Returns.** 0 if the signature was removed, CodaUnreg_NotFound (3) if there is no such signature, CodaUnreg_Busy (1) if a registered class still implements it.

See also: [`Class_unregister`](#class_unregister), [`Signature_register`](#signature_register), [`Signature_fromString`](#signature_fromstring)

### `Signature_dictionary_unlocked`

Get the dictionary of registered signatures.

```c
CDictionary Signature_dictionary_unlocked(void);
```

`Signature_dictionary_unlocked()` returns a dictionary of the registered signature names. The signatures are the names of virtual functions, such as the one declared by OSig$(). The dictionary belongs to the library and is released by `Global_objectsZero()`.

The call does not use Coda_C_Locker. Read the dictionary only while no other thread is registering, or take your own lock around the read. `Signature_fromString()` does use the lock.

**Returns.** A dictionary. It is not to be freed by the caller.

See also: [`Signature_register`](#signature_register), [`Signature_fromString`](#signature_fromstring), [`Class_dictionary_unlocked`](#class_dictionary_unlocked)

### `Signature_register`

Record a signature name.

```c
void Signature_register(Char sig);
```

`Signature_register()` stores the signature string constant `sig` in `Signature_dictionary_unlocked()`. These constants are the keys used to find virtual functions. `codac_sig()` calls it when a function is registered.

It calls Coda_C_Locker around the change when a locker is installed (see `Class_register()`).

```c
#include <coda-c.h>
static int depth=0, calls=0;
static void locker(bool lockit) { if (lockit) { ++depth; ++calls; } else --depth; }
int main(void) {
	cleanO Char sig=Char_Value("example_sig");
	Coda_C_Locker=locker;
	Signature_register(sig);
	Coda_C_Locker=0;
	printf("%d %d\n",calls,depth);
}
```

See also: [`Signature_dictionary_unlocked`](#signature_dictionary_unlocked), [`Signature_fromString`](#signature_fromstring), [`codac_sig`](#codac_sig)

### `Signature_fromString`

Find a registered signature by name.

```c
Char Signature_fromString(char *str);
```

`Signature_fromString()` looks up the signature named `str`. The constant it returns is the one that virtual function lookup compares, so it is what `ORespond3()` needs to find a function by name at run time, for example a function that a plugin registered. A string with the same text does not match.

**Returns.** The signature string constant, or `NULL` if none is registered. The caller does not own it.

```c
#include <coda-c.h>
typedef void OSig$(greet,char* name);
#define class Animal
CodaClassZerosC();
CodaClass(Animal,char,Root);
method$(void,greet,char* name) { printf("Hello, %s\n",name); }
#undef class
int main(void) {
	printf("%d %d\n",Signature_fromString("greet")!=0,Signature_fromString("nothing")!=0);
	}
```

See also: [`Signature_register`](#signature_register), [`Signature_dictionary_unlocked`](#signature_dictionary_unlocked), [`ORespond3`](#orespond3)

### `codac_sig`

Register a virtual function for a class and signature.

```c
void codac_sig(pointer cmux, char *key, pointer data);
```

`codac_sig()` registers the function `data` for the signature `key` in the class object `cmux`, and records the signature with `Signature_register()`. It is normally called through the `CodaSig()` macro, which the method$() macro uses, so programs do not usually call it.

**Notes.** The class must be quiet while methods are added to it: no other thread may call methods on objects of that class, or create them, at the same time. Method calls read the method table without a lock, and adding a method can rebuild the table and free the old one. Coda_C_Locker does not prevent this. It matters when a plugin loaded at run time adds methods to a class that is already in use.

See also: [`Signature_register`](#signature_register), [`ORespond3`](#orespond3), [`obj_`](#obj_-super_)
