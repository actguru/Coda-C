// base.c: the library the host links. Defines class Base and the signature val.
#include <coda-c.h>
struct Base_ { int a; };
typedef int OSig(val)(Obj,int x); sig_(val);
#define class Base
CodaClassZerosC();
CodaClass(Base,struct Base_,Root);
method$(int,val,int x) { return self->a + x; }
void Base_set_a(Base self,int v) { self->a=v; }
#undef class
