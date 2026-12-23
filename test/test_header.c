// coda-c.h must be enough by itself for the macros it defines, so do not include anything else here.
// Compiled but not run.  Run by:  make check
#include "../coda-c.h"

int main(void) {
	cleanO Dictionary d=newO(Dictionary);
	Dictionary_setKey(d,"a",Os("b"));
	Keyword key=Dictionary_scan(d);
	return Dictionary_keywordFromWord(key->word)==key ? 0 : 1;
	}
