// Checks that Memory_SecurityOn really clears an object's memory before it is released.
//
// Built with -O2 and no sanitizers, because the bug it guards against is an optimizer removing the
// wipe. The linker's --wrap=free sends the library's free() calls here, so the block can be looked
// at before it is gone.
#include "../coda-c.h"

void __real_free(void *ptr);
static char *watch=0; static size_t watch_size=0; static int seen=0,dirty=0;

void __wrap_free(void *ptr) {
	if (ptr && ptr==watch) {
		++seen; dirty=0;
		for(size_t j=0;j<watch_size;++j) if (((volatile char *)ptr)[j]) ++dirty;
		}
	__real_free(ptr);
	}

static void destroy_filled(void) {
	Char secret=newOC(Char,4000);
	memset(secret,'S',4000);
	watch=secret-CodaMetaSize; watch_size=4000+CodaMetaSize;
	freeO(secret);
	watch=0;
	}

int main(void) {
	destroy_filled();
	int ok=(seen==1 && dirty==0);
	Memory_SecurityOn=0; destroy_filled();                  // the check itself must be able to see leftovers
	ok=ok && (seen==2 && dirty>=4000);
	printf("%s   test_security_wipe_survives_optimizer\n",(ok ? "ok    " : "not ok"));
	return !ok;
	}
