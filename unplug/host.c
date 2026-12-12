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
		printf("  dlclose done, registries still fine: %d classes\n",({ cleanO Pointer k=Dictionary_AllKeys(Class_dictionary_unlocked()); Pointer_count(k); }));
		}
	printf("done\n");
	return 0;
	}
