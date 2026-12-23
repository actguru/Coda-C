// Virtual calls must work when the program is built with link-time optimization. Signatures are
// compared by address, so the compiler must not make a second copy of a signature's text.
#include "../coda-c.h"

typedef int OSig$(answer);

CodaClassDef(Thing,struct Thing_,Root);
struct Thing_ { huge value,unused; };
#define class Thing
CodaClassZerosC();
CodaClass(Thing,struct Thing_,Root);
method$(int,answer) { return (int)self->value; }
#undef class

int main(void) {
	cleanO Thing thing=newO(Thing); thing->value=42;
	cleanO Char text=Char_Value("text"), info=obj_(Info,text);          // the library's own signature
	int ok=(obj_(answer,thing)==42 && info && strstr(info,"text"));     // and one defined here
	printf("%s   test_virtual_calls_with_lto\n",(ok ? "ok    " : "not ok"));
	return !ok;
	}
