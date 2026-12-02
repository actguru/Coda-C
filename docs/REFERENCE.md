# Coda-C function reference

Generated from `coda-c.h` 3.7 and the entries in `entries.txt` by `mangen.py`. Do not edit by hand.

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
bool Array_addObject(Array self, Obj obj);
bool Array_add(Array self, Obj obj);
```

Appends `obj` to `self`. The array keeps its own reference, so the caller still owns its reference and must release it. To hand the caller's reference to the array instead, use `Array_takeObject()`. `Array_add()` is a macro for `Array_addObject()`.

**Returns.** true. Appending cannot fail.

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
printf("%s %p\n",(char *)Array_sub(a,0),Array_sub(a,1));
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
bool Array_removeAll(Array self);
```

Removes all elements of `self`, releasing each one from the last to the first. It works on arrays of any size.

**Returns.** true if elements were removed, false if the array was already empty.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("a")); Array_add(a,Os("b"));
int ok1=Array_removeAll(a);
int ok2=Array_removeAll(a);
printf("%d %d %d\n",ok1,ok2,Array_count(a));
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

**Returns.** true on success. false if `count` is less than 1 or the range does not lie inside the array, in which case nothing changes.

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

**Returns.** A new `Char` that the caller must release with `freeO()`. An array with no `Char` elements gives an empty string, and a `NULL` `array` gives `NULL`.

```c
cleanO Array a=newO(Array);
Array_add(a,Os("one"));
Array_take(a,Char_Value("two"));
cleanO Char s=Array_Join(a,"+");
printf("%s\n",s);
```

See also: [`Array_takeObject`](#array_takeobject-array_take), [`Char_Value`](#char_value), strlen(3)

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

## Dictionary

### `Dictionary_setKey`, `Dict_set`

Set the value of a key.

```c
void Dictionary_setKey(Dictionary self, char *key, Obj obj);
void Dict_set(Dictionary self, char *key, Obj obj);
```

Sets `key` to `obj` in `self`. The key string is copied, and the dictionary keeps its own reference to `obj`, so the caller still owns its reference and must release it. Use `Dictionary_takeKey()` to hand the caller's reference over instead.

If the key already exists its old value is released and replaced. A `NULL` `obj` removes the key. `Dict_set()` is a macro for `Dictionary_setKey()`.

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

**Returns.** The value, or `NULL` if the key is not present.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"a",Os("one"));
printf("%s %p\n",(char *)Dictionary_subKey(d,"a"),Dictionary_subKey(d,"b"));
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

### `Dictionary_AllKeys`

List the keys of a dictionary.

```c
Pointer Dictionary_AllKeys(Dictionary self);
```

Returns the keys of `self` as an array of string pointers, in the order they were added. The strings belong to the dictionary and are valid until the key is removed or the dictionary changes.

**Returns.** A new `Pointer` that the caller must release with `freeO()`, or `NULL` if the dictionary is empty.

```c
cleanO Dictionary d=newO(Dictionary);
Dictionary_setKey(d,"first",Os("1"));
Dictionary_setKey(d,"second",Os("2"));
cleanO Pointer keys=Dictionary_AllKeys(d);
char **k=(char **)keys;
printf("%s %s\n",k[0],k[1]);
```

See also: [`Dictionary_scan`](#dictionary_scan), [`Dictionary_get_count`](#dictionary_get_count-dictionary_count)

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

See also: [`Dictionary_next`](#dictionary_next), [`Dictionary_keywordSub`](#dictionary_keywordsub), [`Dictionary_AllKeys`](#dictionary_allkeys)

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
printf("%s %p\n",k->word,Dictionary_next(k));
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
printf("%s %s %p\n",Dictionary_keywordSub(d,0)->word,Dictionary_keywordSub(d,1)->word,Dictionary_keywordSub(d,2));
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
printf("%p\n",Dictionary_name(d));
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
for(int j=0;j<40;++j) { char k[16]; sprintf(k,"k%d",j); Dictionary_setKey(d,k,Os("x")); }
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

```c
static uint32_t sum(const char *s) { uint32_t h=0; while(*s) h+=(unsigned char)*s++; return h; }
int main(void) {
    cleanO Dictionary d=newO(Dictionary);
    for(int j=0;j<40;++j) { char k[16]; sprintf(k,"k%d",j); Dictionary_setKey(d,k,Os("x")); }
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

Builds a hash index for `dict` now, using the library's default hash. The default is FNV-1a followed by a final mixing step.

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

## Keyword

### `Keyword_Value`

Create a standalone keyword object.

```c
Keyword Keyword_Value(char *word, Obj item);
```

Creates a `Keyword` holding a copy of `word` and a reference to `item`. The keyword keeps its own reference, so the caller still owns its reference to `item`.

**Returns.** A new `Keyword` that the caller must release with `freeO()`. Releasing it releases the item.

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
