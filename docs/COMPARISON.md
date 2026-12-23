# The same program in plain C and in Coda-C

This page shows one small program written twice. It keeps circles and rectangles in one list, calls a virtual function to get the area of each, and puts the big ones in a second list that shares the same objects. Both programs print:

```text
Circle    wheel 12.57
Rectangle door   2.00
Rectangle wall  12.00
2 big shapes, first is wheel
```

The plain C version is written the way a careful C programmer might write it, with a base struct, a table of function pointers and a reference count. The Coda-C version does not use the optional short macros (`$`, `_` and `ei`), so everything in it is ordinary C plus a few names from `coda-c.h`.

## At a glance

| | Plain C | Coda-C |
| --- | --- | --- |
| Lines of code, without comments and blank lines | 73 | 54 |
| Code you write only to support objects and lists | Class table, reference count, base setup and cleanup, growing list | A few class macros |
| Virtual call | `shape->type->area(shape)` | `obj_(area,shape)` |
| Release at the end of a scope | A call you must remember, on every way out | `cleanO` |
| Name of an object's class | A field you add and fill in | `kindO(shape)` |
| Wrong object type | Often a compile error | Usually found when the program runs |
| Needs | Any C compiler | gcc or clang, and Coda-C |

## Plain C

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Shape: the base class ---- */
typedef struct Shape Shape;
typedef struct {                              /* the virtual functions of a class */
	const char *kind;
	double (*area)(const Shape *self);
	void (*destroy)(Shape *self);
	} ShapeClass;
struct Shape { const ShapeClass *type; int refs; char *name; };

static void *check(void *memory) {
	if (!memory) { fprintf(stderr,"out of memory\n"); abort(); }
	return memory;
	}
static void shape_init(Shape *self,const ShapeClass *type,const char *name) {
	self->type=type; self->refs=1;
	self->name=check(malloc(strlen(name)+1)); strcpy(self->name,name);
	}
static void shape_destroy(Shape *self) { free(self->name); free(self); }
static Shape *shape_keep(Shape *self) { ++self->refs; return self; }
static void shape_free(Shape *self) {
	if (self && --self->refs==0) self->type->destroy(self);
	}

/* ---- Circle ---- */
typedef struct { Shape base; double radius; } Circle;
static double circle_area(const Shape *self) {
	const Circle *circle=(const Circle *)self;
	return 3.14159265*circle->radius*circle->radius;
	}
static const ShapeClass circle_class={ "Circle",circle_area,shape_destroy };
static Shape *circle_new(const char *name,double radius) {
	Circle *self=check(calloc(1,sizeof(Circle)));
	shape_init(&self->base,&circle_class,name);
	self->radius=radius;
	return &self->base;
	}

/* ---- Rectangle ---- */
typedef struct { Shape base; double width,height; } Rectangle;
static double rectangle_area(const Shape *self) {
	const Rectangle *rectangle=(const Rectangle *)self;
	return rectangle->width*rectangle->height;
	}
static const ShapeClass rectangle_class={ "Rectangle",rectangle_area,shape_destroy };
static Shape *rectangle_new(const char *name,double width,double height) {
	Rectangle *self=check(calloc(1,sizeof(Rectangle)));
	shape_init(&self->base,&rectangle_class,name);
	self->width=width; self->height=height;
	return &self->base;
	}

/* ---- A list that grows and shares its shapes ---- */
typedef struct { Shape **items; int count,capacity; } ShapeList;
static void list_take(ShapeList *list,Shape *shape) {        /* the list now owns the reference */
	if (list->count==list->capacity) {
		list->capacity=(list->capacity ? list->capacity*2 : 8);
		list->items=check(realloc(list->items,list->capacity*sizeof(Shape *)));
		}
	list->items[list->count++]=shape;
	}
static void list_add(ShapeList *list,Shape *shape) { list_take(list,shape_keep(shape)); }
static void list_clear(ShapeList *list) {
	for(int j=0;j<list->count;++j) shape_free(list->items[j]);
	free(list->items); *list=(ShapeList){0};
	}

int main(void) {
	ShapeList all={0},big={0};
	list_take(&all,circle_new("wheel",2));
	list_take(&all,rectangle_new("door",1,2));
	list_take(&all,rectangle_new("wall",4,3));

	for(int j=0;j<all.count;++j) {
		Shape *shape=all.items[j];
		double size=shape->type->area(shape);               /* virtual call */
		printf("%-9s %-5s %5.2f\n",shape->type->kind,shape->name,size);
		if (size>5) list_add(&big,shape);                   /* shared by both lists */
		}
	list_clear(&all);
	printf("%d big shapes, first is %s\n",big.count,big.items[0]->name);
	list_clear(&big);
	return 0;
	}
```

## Coda-C

```c
#include <coda-c.h>

/* ---- Shape: the base class ---- */
typedef double OSig$(area);                   /* a virtual function: double area(Obj self) */
struct Shape_ { Char name; };
CodaClassDef(Shape,struct Shape_,Root);

#define class Shape
CodaClassZeros(itor,kize,etor,ekeep,bits);
static void Shape_dtor(Shape self) { freeO(self->name); }
CodaClass(Shape,struct Shape_,Root);
Char Shape_name(Obj self) { return ((Shape)spindleO(self,&Isa_Shape))->name; }
void Shape_set_name(Obj self,char *name) {
	Shape shape=spindleO(self,&Isa_Shape);
	setO_take(shape->name,Char_Value(name));
	}
#undef class

/* ---- Circle ---- */
struct Circle_ { double radius,unused; };
#define class Circle
CodaClassZerosC();
CodaClass(Circle,struct Circle_,Shape);
method$(double,area) { return 3.14159265*self->radius*self->radius; }
Circle Circle_New(char *name,double radius) {
	Circle self=newO(Circle); Shape_set_name(self,name);
	self->radius=radius;
	return self;
	}
SubClassOk();
#undef class

/* ---- Rectangle ---- */
struct Rectangle_ { double width,height; };
#define class Rectangle
CodaClassZerosC();
CodaClass(Rectangle,struct Rectangle_,Shape);
method$(double,area) { return self->width*self->height; }
Rectangle Rectangle_New(char *name,double width,double height) {
	Rectangle self=newO(Rectangle); Shape_set_name(self,name);
	self->width=width; self->height=height;
	return self;
	}
SubClassOk();
#undef class

int main(void) {
	cleanO Array big=newO(Array);
	{
		cleanO Array all=newO(Array);
		Array_take(all,Circle_New("wheel",2));
		Array_take(all,Rectangle_New("door",1,2));
		Array_take(all,Rectangle_New("wall",4,3));

		for(int j=0;j<Array_count(all);++j) {
			Obj shape=Array_sub(all,j);
			double size=obj_(area,shape);                   /* virtual call */
			printf("%-9s %-5s %5.2f\n",kindO(shape),Shape_name(shape),size);
			if (size>5) Array_add(big,shape);               /* shared by both arrays */
			}
		}                                                   /* 'all' is released here */
	printf("%d big shapes, first is %s\n",Array_count(big),Shape_name(Array_sub(big,0)));
	return 0;
	}                                                       /* and 'big' here */
```

## What changes

**Ownership is in the names.** `Array_take` hands your reference to the array. `Array_add` keeps one of its own, so `big` can still use a shape after `all` is gone. The plain C version follows the same rule with `list_take` and `list_add`, but it had to invent the rule and the code behind it, and the next project will invent a different one.

**Cleanup follows the scope.** `cleanO` releases a variable when its scope ends, also after an early `return` or `break`. In plain C, each way out of a function needs its own cleanup calls.

**A new kind of object is only its own code.** Adding a triangle to either program takes a struct, a constructor and an `area` function. A new virtual function is where they differ: plain C needs a new field in `ShapeClass` and a value for it in every class table. In Coda-C you declare it once, and only the classes that have it mention it. Calling it on a class that doesn't have it stops the program with a message, and `OResponds` lets you ask first.

**The support code is shared and tested.** The list, the reference count and the class table in the plain C version are short, but they are new code in every program. In Coda-C they come from the library, which has its own [test suite](TESTING.md).

## What plain C does better

- **Type checking.** The compiler rejects a `ShapeList` passed where a `Shape *` belongs. A Coda-C `Obj` is a `void *`, so that kind of mistake is usually found only when the program runs.
- **Speed of a virtual call.** Plain C follows two pointers. Coda-C looks the function up in a small hash table.
- **No dependency.** Plain C needs no library, works with every compiler, and its license is your own choice.
- **Nothing new to learn.** Every C programmer can read it. Coda-C adds the `#define class` ... `#undef class` block, and a local variable must not have the same name as a virtual function that you call in the same scope.

For one class and one list, plain C is a good choice. Coda-C pays off as a program gains more classes, more containers and more places where objects are shared.

## Try it

Save the Coda-C version as `shapes2.c` and, with Coda-C installed:

```sh
cc -std=gnu17 shapes2.c -lcoda-c -o shapes2
./shapes2
```

[USAGE.md](USAGE.md) explains each step of writing a class. [EXAMPLES.md](EXAMPLES.md) has more programs.
