// plugin.c: a plugin that can be unloaded with Class_unregister().
#include <coda-c.h>
typedef int OSig(val)(Obj,int x);          // declared by the host's Base library
extern ConstChar sig_val;
typedef Char OSig$(describe);              // a NEW signature, defined by the plugin
CodaClassDef(Base,struct Base_,Root);      // Base is incomplete here: the plugin never touches its fields

struct Plugin_ { huge n, unused; };
#define class Plugin
CodaClassZerosC();
CodaClass(Plugin,struct Plugin_,Base);
method$(int,val,int x) { return super_(val,self,x)+1000; }
method$(Char,describe) { return Char_F("Plugin part n=%lld",(long long)self->n); }
SubClassOk();
#undef class

// Returns 0 when the plugin may now be dlclose()d, or why not: Class_unregister() codes 1 = objects alive,
// 2 = another class derives from Plugin. Call it from one thread, or install Coda_C_Locker, and do not
// use the plugin's classes afterwards.
int plugin_unload(void) {
	int why=Class_unregister(&Isa_Plugin);       // checks the instance count and the subclasses, frees the method table
	if (why) return why;
	Signature_unregister("describe");            // the plugin's own signature; "val" belongs to Base and would be refused
	return 0;
	}
