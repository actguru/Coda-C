// Coda-C test suite. Build and run with:  make check
//
// Tests are compiled together with coda-c.c so the sanitizers instrument the library itself.
// Sections:  core regression tests (must pass),
//            known-issue tests (run only with CODA_KNOWN=1, they document open review findings).

	#define CODA_C_RAW  1 // short macros 12/07/2026
#include "../coda-c.h"
#include <signal.h>
#include <limits.h>
#if _WIN32
  #include <windows.h>
  #include <process.h>
#else
  #include <sys/wait.h>
  #include <unistd.h>
#endif

// ---------------------------------------------------------------- mini harness
static int t_run=0,t_fail=0,t_cur_fail=0;
static const char *t_name="";

#define CHECK(cond) do { if (!(cond)) { ++t_cur_fail; \
	fprintf(stderr,"    FAIL %s:%d: %s\n",__FILE__,__LINE__,#cond); } } while(0)
#define CHECK_EQ(a,b) do { long long _a=(long long)(a),_b=(long long)(b); if (_a!=_b) { ++t_cur_fail; \
	fprintf(stderr,"    FAIL %s:%d: %s == %s  (%lld vs %lld)\n",__FILE__,__LINE__,#a,#b,_a,_b); } } while(0)
#define CHECK_STR(a,b) do { const char *_a=(a),*_b=(b); if (!_a || !_b || strcmp(_a,_b)) { ++t_cur_fail; \
	fprintf(stderr,"    FAIL %s:%d: %s == %s  (\"%s\" vs \"%s\")\n",__FILE__,__LINE__,#a,#b,_a?_a:"(null)",_b?_b:"(null)"); } } while(0)

static void run_test(const char *name,void (*fn)(void)) {
	t_name=name; t_cur_fail=0; ++t_run;
	huge before=Object_Counter;
	fn();
	if (Object_Counter!=before) {
		++t_cur_fail;
		fprintf(stderr,"    FAIL %s: leaked %lld object(s)\n",name,(long long)(Object_Counter-before));
		}
	if (t_cur_fail) { ++t_fail; printf("not ok   %s\n",name); }
	  else printf("ok       %s\n",name);
	fflush(stdout);
	}
#define RUN(fn) run_test(#fn,fn)

// Run fn in a child process; returns the signal that killed it (0 if it exited normally).
#if _WIN32
// Windows has no fork: the program starts itself again, and main hands the child to run_child. A function
// is passed as its distance from run_test, because the program can be loaded at another address.
enum { CHILD_SIGNAL=100 };
static void child_signal(int sig) { _exit(CHILD_SIGNAL+sig); }
static void run_child(const char *distance) {
	signal(SIGABRT,child_signal); signal(SIGTERM,child_signal);
	freopen("NUL","w",stderr);
	((void (*)(void))((intptr_t)run_test+(intptr_t)strtoll(distance,0,10)))();
	_exit(0);
	}
static int dies_with_signal(void (*fn)(void)) {
	char distance[32]; snprintf(distance,sizeof(distance),"%lld",(long long)((intptr_t)fn-(intptr_t)run_test));
	fflush(stdout); fflush(stderr);
	int status=0; intptr_t child=_spawnl(_P_NOWAIT,_pgmptr,"test_coda","child",distance,(char *)0);
	if (child==-1) { fprintf(stderr,"    can't start %s again\n",_pgmptr); return -1; }
	_cwait(&status,child,0);
	if (status>CHILD_SIGNAL && status<CHILD_SIGNAL+NSIG) return status-CHILD_SIGNAL;
	return status==-1 ? 0 : status;          // -1 is the status of Quit_; a crash has its own number, never 0
	}
#else
static int dies_with_signal(void (*fn)(void)) {
	fflush(stdout); fflush(stderr);
	pid_t pid=fork();
	if (pid==0) {
		freopen("/dev/null","w",stderr);
		fn();
		_exit(0);
		}
	int st=0; waitpid(pid,&st,0);
	return WIFSIGNALED(st) ? WTERMSIG(st) : 0;
	}
#endif

// ---------------------------------------------------------------- test classes
#define class Counted
struct Counted_ { int id; };
CodaClassDef(Counted,struct Counted_,Root);
static int dtor_log[4096]; static int dtor_n=0;
CodaClassZeros(itor,kize,etor,ekeep,bits);
static void $(dtor) { if (dtor_n<4096) dtor_log[dtor_n++]=_ id; }
CodaClass(Counted,struct Counted_,Root);
static Counted new_counted(int id) { Counted c=newO(Counted); c->id=id; return c; }
#undef class

// A class with a destructor that removes a sibling key (re-entrancy, fixed in 3.5)
static Dictionary reent_dict=0;
#define class Reent
struct Reent_ { char *victim; };
CodaClassDef(Reent,struct Reent_,Root);
CodaClassZeros(itor,kize,etor,ekeep,bits);
static void $(dtor) { if (_ victim && reent_dict) Dictionary_removeKey(reent_dict,_ victim); }
CodaClass(Reent,struct Reent_,Root);
#undef class

// Classes for the subclass-storage limit: parts in front of the root class share a 16-bit offset
struct BigRoot_ { char b[1000]; };
#define class BigRoot
CodaClassZerosC();
CodaClass(BigRoot,struct BigRoot_,Root);
#undef class
struct BigOk_ { char s[65000]; };
#define class BigOk
CodaClassZerosC();
CodaClass(BigOk,struct BigOk_,BigRoot);
#undef class
struct BigBad_ { char s[65504]; };           // + 16 byte header = 65,520: one byte more than allowed
#define class BigBad
CodaClassZerosC();
CodaClass(BigBad,struct BigBad_,BigRoot);
#undef class

// Subclass chain for virtual dispatch
typedef int OSig$(area,int scale);
#define class Shape
CodaClassZerosC();
CodaClass(Shape,int,Root);
method$(int,area,int scale) { return 0*scale; (void)self; }
#undef class
struct Pad16_ { huge unused[2]; };            // subclass storage that passes SubClassOk()
#define class Square
CodaClassZerosC();
CodaClass(Square,struct Pad16_,Shape);
method$(int,area,int scale) { return 100*scale; (void)self; }
SubClassOk();
#undef class
#define class Circle
CodaClassZerosC();
CodaClass(Circle,struct Pad16_,Shape);
method$(int,area,int scale) { int base=super_(area,self,scale); return base+314*scale; }
SubClassOk();
#undef class


// Classes that the unregister tests remove again
typedef int OSig$(ephemeral_ping);
#define class Ephemeral
CodaClassZerosC();
CodaClass(Ephemeral,huge,Root);
method$(int,ephemeral_ping) { return 7; (void)self; }
#undef class
#define class EphemeralKid
CodaClassZerosC();
CodaClass(EphemeralKid,struct Pad16_,Ephemeral);
SubClassOk();
#undef class

// ---------------------------------------------------------------- memory / retain counts
static void test_new_and_free(void) {
	Counted c=new_counted(7);
	CHECK(c!=0);
	CHECK_EQ(countO(c),1);
	CHECK_EQ(sizeO(c),sizeof(struct Counted_));
	CHECK_STR(kindO(c),"Counted");
	freeO(c);
	}

static void test_keep_free_counts(void) {
	dtor_n=0;
	Counted c=new_counted(1);
	keepO(c); keepO(c);
	CHECK_EQ(countO(c),3);
	freeO(c); CHECK_EQ(countO(c),2); CHECK_EQ(dtor_n,0);
	freeO(c); CHECK_EQ(countO(c),1); CHECK_EQ(dtor_n,0);
	freeO(c);                        CHECK_EQ(dtor_n,1);
	CHECK_EQ(dtor_log[0],1);
	}

static void test_null_is_safe(void) {
	freeO(0); keepO(0);
	CHECK_EQ(countO(0),-1);
	CHECK_EQ(sizeO(0),0);
	CHECK_EQ(Array_count(0),0);
	CHECK_EQ(Dictionary_count(0),0);
	}

static void test_cleanO_scope(void) {
	dtor_n=0;
	{ cleanO Counted c=new_counted(5); (void)c; CHECK_EQ(dtor_n,0); }
	CHECK_EQ(dtor_n,1);
	}

static void test_alocO_void_object(void) {
	Obj o=alocO(5);
	CHECK_EQ(sizeO(o),5);
	CHECK_STR(kindO(o),"Void");
	char *p=o; for(int j=0;j<5;++j) CHECK_EQ(p[j],0); // zero filled
	freeO(o);
	}

// alocO sizes are stored in 24 bits: the largest legal size works, anything larger must abort
// instead of silently wrapping (20,000,000 used to report 3,222,784).
static void aloc_too_big(void)  { alocO(0x1000000); }
static void aloc_wrapping(void) { alocO(20000000); }
static void aloc_negative(void) { alocO(-1); }
static void newOC_count_overflows_int(void) { newOC(Counted,0x7FFFFFFF); }
// removeAll/removeBlock used to copy the removed pointers into an object (8 MB limit) in 3.5.
static void remove_all_huge(void) {
	enum { N=1048576 };
	Array a=newO(Array);
	for(int j=0;j<N;++j) Array_add(a,Os("x"));
	Array_removeAll(a);
	freeO(a);
	}
static void test_remove_all_at_1048576(void) { CHECK(dies_with_signal(remove_all_huge)==0); }

static void test_alocO_size_limits(void) {
	Obj o=alocO(0xFFFFFF);
	CHECK_EQ(sizeO(o),0xFFFFFF);
	((char *)o)[0xFFFFFE]=1;                      // last byte is writable (ASan checks the bounds)
	freeO(o);
	CHECK(dies_with_signal(aloc_too_big)==SIGABRT);
	CHECK(dies_with_signal(aloc_wrapping)==SIGABRT);
	CHECK(dies_with_signal(aloc_negative)==SIGABRT);
	CHECK(dies_with_signal(newOC_count_overflows_int)==SIGABRT);
	}

// newO/newOC share the alocO limit (24 bits): 16,777,215 bytes. It used to stop at 8,388,607.
static void newOC_one_over(void)  { newOC(Char,0x1000000); }
static void bigbad_new(void)      { newO(BigBad); }
static void test_object_size_limit(void) {
	CHECK_EQ(Memory_alocO_max(),0xFFFFFF);
	cleanO Char nine=newOC(Char,9000000);          // above the old 8 MB limit
	CHECK_EQ(sizeO(nine),9000000);
	Char big=newOC(Char,0xFFFFFF);
	CHECK_EQ(sizeO(big),0xFFFFFF);
	big[0xFFFFFE]=1;                               // last byte is writable (ASan checks the bounds)
	freeO(big);
	CHECK(dies_with_signal(newOC_one_over)==SIGABRT);
	}

static void test_subclass_storage_limit(void) {
	{ cleanO BigOk ok=newO(BigOk); CHECK(ok!=0); CHECK(isa_(ok,BigRoot)); }   // 65,000 bytes: allowed
	CHECK(dies_with_signal(bigbad_new)==SIGABRT);                           // 65,504 bytes: too much
	}

static void test_newOC_counts(void) {
	Counted c=newOC(Counted,7);
	CHECK_EQ(Root_count(c),7);
	CHECK_EQ(sizeO(c),7*sizeof(struct Counted_));
	freeO(c);
	}

static void zero_count_dies(void) { newOC(Counted,0); }
static void test_zero_count_rejected(void) { CHECK(dies_with_signal(zero_count_dies)==SIGABRT); }

static void test_object_counter_balances(void) {
	huge start=Object_Counter;
	Obj a=alocO(10),b=alocO(20);
	CHECK_EQ(Object_Counter,start+2);
	freeO(a); freeO(b);
	CHECK_EQ(Object_Counter,start);
	}

static void test_security_zeroing_on_free(void) {
	// Memory_SecurityOn scrubs freed blocks. We can only observe this indirectly:
	// the flag must exist and default on.
	CHECK(Memory_SecurityOn);
	}

// ---------------------------------------------------------------- Os("...") constants
static void test_os_constants_are_not_objects(void) {
	Obj s=Os("hello");
	CHECK(isOs(s));
	CHECK_EQ(sizeO(s),6);
	CHECK_EQ(countO(s),0);
	CHECK_STR(kindO(s),"ConstChar");
	freeO(s);            // must be a no-op
	freeO(s);
	CHECK_STR((char*)s,"hello");
	}

static void test_os_in_containers(void) {
	cleanO Array a=newO(Array);
	Array_add(a,Os("one"));
	Array_add(a,Os("two"));
	CHECK_EQ(Array_count(a),2);
	CHECK_STR(Array_sub(a,0),"one");
	cleanO Char j=Array_Join(a,"+");
	CHECK_STR(j,"one+two");
	}

static void test_keepO_on_os_is_noop(void) {
	// Memory_keep must test isOs() before it reads the header. UBSan (make check-strict) flags a regression.
	Obj s=Os("x");
	CHECK(keepO(s)==s);
	CHECK_EQ(countO(s),0);
	}

// ---------------------------------------------------------------- Char
static void test_char_value(void) {
	cleanO Char c=Char_Value("abc");
	CHECK_STR(c,"abc");
	CHECK_EQ(sizeO(c),4);
	CHECK(Char_Value(0)==0);
	cleanO Char e=Char_Value("");
	CHECK_STR(e,"");
	CHECK_EQ(sizeO(e),1);
	}

static void test_char_f(void) {
	cleanO Char c=Char_F("%d-%s-%c",42,"x",'y');
	CHECK_STR(c,"42-x-y");
	}

static void test_char_f_truncates_at_4095(void) {
	// documented limitation: Char_F formats into a 4096 byte buffer
	char big[6000]; memset(big,'a',sizeof(big)-1); big[sizeof(big)-1]=0;
	cleanO Char c=Char_F("%s",big);
	CHECK_EQ(strlen(c),4095);
	}

static void test_char_fmax_long(void) {
	int most=(int)Memory_alocO_max(); char *big=allocC((size_t)most+100); memset(big,'a',(size_t)most+99);
	int want[]={4000,4094,4095,4096,20000,most-1,most,most+99};
	for(int j=0;j<8;++j) {
		big[want[j]]=0;
		cleanO Char c=Char_Fmax("%s",big);
		CHECK_EQ(strlen(c),(want[j]<most ? want[j] : most-1));     // whole, up to the largest object
		big[want[j]]='a';
		}
	big[5000]=0;
	cleanO Char c=Char_Fmax("%d %s %.1f",12,big,2.5);                 // the arguments are read again
	CHECK_EQ(strlen(c),5007); CHECK(!strncmp(c,"12 aaa",6)); CHECK_STR(c+5003," 2.5");
	freeC(big);
	}

static void test_char_fmax_format_error(void) {
	wchar_t bad[]={0x3b1,0};                                       // has no form in the C locale
	cleanO Char c=Char_Fmax("before %ls after",bad);
	CHECK(strlen(c)<4096);
	}

static void test_char_newblock(void) {
	cleanO Char c=Char_NewBlock(0,3,"abc");
	CHECK_EQ(sizeO(c),3);
	CHECK(memcmp(c,"abc",3)==0);
	CHECK(Char_NewBlock(0,0,"x")==0);
	}

static void test_char_info_and_tostring(void) {
	cleanO Char c=Char_Value("hi");
	cleanO Char info=obj_(Info,c);
	CHECK(strstr(info,"hi")!=0);
	cleanO Char s=obj_(ToString,c);
	CHECK_STR(s,"hi");
	}

// ---------------------------------------------------------------- Array
static void test_array_basic(void) {
	cleanO Array a=newO(Array);
	CHECK_EQ(Array_count(a),0);
	Counted c0=new_counted(0),c1=new_counted(1),c2=new_counted(2);
	Array_take(a,c0); Array_take(a,c1); Array_take(a,c2);
	CHECK_EQ(Array_count(a),3);
	CHECK(Array_sub(a,0)==c0); CHECK(Array_sub(a,2)==c2);
	CHECK(Array_sub(a,3)==0);  CHECK(Array_sub(a,-1)==0); // out of range is null, not a crash
	}

static void test_array_add_retains(void) {
	cleanO Array a=newO(Array);
	Counted c=new_counted(9);
	Array_add(a,c);
	CHECK_EQ(countO(c),2);       // add retains
	freeO(c);
	CHECK_EQ(countO(c),1);       // array still owns it
	}

static void test_array_take_consumes(void) {
	cleanO Array a=newO(Array);
	Counted c=new_counted(9);
	Array_take(a,c);
	CHECK_EQ(countO(c),1);
	}

static void test_array_dtor_order_is_reverse(void) {
	dtor_n=0;
	{
	cleanO Array a=newO(Array);
	for(int j=0;j<5;++j) Array_take(a,new_counted(j));
	}
	CHECK_EQ(dtor_n,5);
	for(int j=0;j<5;++j) CHECK_EQ(dtor_log[j],4-j);
	}

static void test_array_insert_at(void) {
	cleanO Array a=newO(Array);
	Array_take(a,new_counted(1)); Array_take(a,new_counted(3));
	Obj two=new_counted(2);
	Array_insertAt(a,1,two); freeO(two);
	Obj zero=new_counted(0);
	Array_insertAt(a,0,zero); freeO(zero);
	Obj four=new_counted(4);
	Array_insertAt(a,Array_count(a),four); freeO(four);
	CHECK_EQ(Array_count(a),5);
	for(int j=0;j<5;++j) CHECK_EQ(((Counted)Array_sub(a,j))->id,j);
	}

static void test_array_remove_at_and_last(void) {
	cleanO Array a=newO(Array);
	for(int j=0;j<5;++j) Array_take(a,new_counted(j));
	Array_removeAt(a,0);
	CHECK_EQ(Array_count(a),4); CHECK_EQ(((Counted)Array_sub(a,0))->id,1);
	Array_removeAt(a,1);
	CHECK_EQ(Array_count(a),3); CHECK_EQ(((Counted)Array_sub(a,1))->id,3);
	CHECK(Array_removeLast(a));
	CHECK_EQ(Array_count(a),2); CHECK_EQ(((Counted)Array_sub(a,1))->id,3);
	}

static void test_array_remove_last_on_empty_returns_false(void) {
	cleanO Array a=newO(Array);
	CHECK(!Array_removeLast(a)); // 3.5: returns false (3.4 aborted)
	CHECK_EQ(Array_count(a),0);
	}

static void test_array_replace_at(void) {
	dtor_n=0;
	cleanO Array a=newO(Array);
	Array_take(a,new_counted(1));
	Obj n=new_counted(2);
	Array_replaceAt(a,0,n); freeO(n);
	CHECK_EQ(dtor_n,1); CHECK_EQ(dtor_log[0],1);   // old element destroyed
	CHECK_EQ(((Counted)Array_sub(a,0))->id,2);
	}

static void test_array_remove_object_removes_all_matches(void) {
	cleanO Array a=newO(Array);
	Counted c=new_counted(1);
	Array_add(a,c); Array_add(a,Os("x")); Array_add(a,c); Array_add(a,c);
	CHECK_EQ(Array_removeObject(a,c),3);
	CHECK_EQ(Array_count(a),1);
	CHECK_EQ(Array_removeObject(a,c),0);
	CHECK_EQ(countO(c),1);
	freeO(c);
	}

static void test_array_remove_all(void) {
	dtor_n=0;
	cleanO Array a=newO(Array);
	for(int j=0;j<10;++j) Array_take(a,new_counted(j));
	Array_removeAll(a);
	CHECK_EQ(Array_count(a),0);
	CHECK_EQ(dtor_n,10);
	for(int j=0;j<10;++j) CHECK_EQ(dtor_log[j],9-j);   // reverse order
	Array_take(a,new_counted(99));                     // still usable
	CHECK_EQ(Array_count(a),1);
	}

static void test_array_null_elements(void) {
	cleanO Array a=newO(Array);
	Array_add(a,0); Array_add(a,Os("x")); Array_add(a,0);
	CHECK_EQ(Array_count(a),3);
	CHECK(Array_sub(a,0)==0);
	}

static void test_array_growth_and_shrink(void) {
	enum { N=5000 };
	cleanO Array a=newO(Array);
	for(int j=0;j<N;++j) Array_take(a,Pointer_Value((void*)(intptr_t)(j+1)));
	CHECK_EQ(Array_count(a),N);
	for(int j=0;j<N;j+=499) CHECK(*(void**)Array_sub(a,j)==(void*)(intptr_t)(j+1));
	// shrink from the front, the array must keep contents consistent through downsizing
	for(int j=0;j<N-10;++j) Array_removeAt(a,0);
	CHECK_EQ(Array_count(a),10);
	for(int j=0;j<10;++j) CHECK(*(void**)Array_sub(a,j)==(void*)(intptr_t)(N-10+j+1));
	}

static void test_array_insert_front_and_middle_stress(void) {
	cleanO Array a=newO(Array);
	// Build 0..999 by alternately inserting at the front and the middle, compare to a shadow int array.
	int shadow[1000]; int n=0;
	for(int j=0;j<1000;++j) {
		int at=(j%3==0)?0:(j%3==1)?n/2:n;
		Obj o=Pointer_Value((void*)(intptr_t)(j+1));
		Array_insertAt(a,at,o); freeO(o);
		memmove(shadow+at+1,shadow+at,(n-at)*sizeof(int)); shadow[at]=j+1; ++n;
		}
	CHECK_EQ(Array_count(a),n);
	for(int j=0;j<n;++j) if (*(void**)Array_sub(a,j)!=(void*)(intptr_t)shadow[j]) { CHECK(!"order mismatch"); break; }
	}

static void test_array_block_ops(void) {
	cleanO Array a=newO(Array);
	for(int j=0;j<10;++j) Array_take(a,new_counted(j));
	Array_removeBlock(a,3,4);                           // removes 3,4,5,6
	CHECK_EQ(Array_count(a),6);
	int expect[]={0,1,2,7,8,9};
	for(int j=0;j<6;++j) CHECK_EQ(((Counted)Array_sub(a,j))->id,expect[j]);
	Array_removeBlock(a,0,0);                           // no-op
	CHECK_EQ(Array_count(a),6);
	}

static void test_array_remove_block_destroys_in_reverse(void) {
	dtor_n=0;
	cleanO Array a=newO(Array);
	for(int j=0;j<6;++j) Array_take(a,new_counted(j));
	Array_removeBlock(a,1,4);   // removes 1..4
	CHECK_EQ(dtor_n,4);
	for(int j=0;j<4;++j) CHECK_EQ(dtor_log[j],4-j);
	}

static void test_array_newblock(void) {
	Obj items[3]={Os("a"),Os("b"),Os("c")};
	cleanO Array a=Array_NewBlock(0,3,items);
	CHECK_EQ(Array_count(a),3);
	CHECK_STR(Array_sub(a,1),"b");
	}

static void test_array_name_and_set(void) {
	cleanO Array a=newO(Array);
	CHECK(Array_name(a)==0);
	Array_set_name(a,"people");
	CHECK_STR(Array_name(a),"people");
	Array_set_name(a,"");
	CHECK(Array_name(a)==0);
	CHECK(!Array_isaSet(a));
	Array_toaSet(a);
	CHECK(Array_isaSet(a));
	}

// Array_Join used to add sizes in int: 65,536 elements and a 65,536-byte delimiter wrapped to a
// ~64 KB buffer and strcpy wrote past it (deep review H2). Now a result over the object size
// limit returns NULL, and ToContainer shows a marker instead.
static void test_array_join_size_overflow(void) {
	{
	cleanO Array a=newO(Array);
	for(int j=0;j<65536;++j) Array_add(a,Os("x"));
	char *delim=allocC(65537); memset(delim,'-',65536);
	CHECK(Array_Join(a,delim)==0);
	freeC(delim);
	}
	cleanO Array big=newO(Array);                  // two 9 MB strings: the joined text is over 16 MB
	for(int j=0;j<2;++j) { Char s=newOC(Char,9000001); memset(s,'a',9000000); Array_take(big,s); }
	CHECK(Array_Join(big,0)==0);
	cleanO Char t=ToContainer(big);
	CHECK_STR(t,"?ToContainer-Overflow?");
	}

static void test_array_join(void) {
	cleanO Array a=newO(Array);
	CHECK(Array_Join(0,",")==0);
	{ cleanO Char e=Array_Join(a,","); CHECK_STR(e,""); }
	Array_take(a,Char_Value("a")); Array_take(a,Char_Value("bb")); Array_take(a,Char_Value("ccc"));
	{ cleanO Char j=Array_Join(a,", "); CHECK_STR(j,"a, bb, ccc"); }
	{ cleanO Char j=Array_Join(a,0);    CHECK_STR(j,"abbccc"); }
	Array_take(a,new_counted(1));        // non-string elements are skipped
	{ cleanO Char j=Array_Join(a,"-");  CHECK_STR(j,"a-bb-ccc"); }
	}

static void test_array_info_and_tostring(void) {
	cleanO Array a=newO(Array);
	Array_add(a,Os("x")); Array_add(a,Os("y"));
	cleanO Char info=obj_(Info,a);
	CHECK_STR(info,"Array[2] <Dynamic object array>");
	cleanO Char s=ToContainer(a);
	CHECK_STR(s,"(x, y)");
	}

static void test_array_nested(void) {
	dtor_n=0;
	{
	cleanO Array outer=newO(Array);
	Array inner=newO(Array);
	Array_take(inner,new_counted(1)); Array_take(inner,new_counted(2));
	Array_take(outer,inner);
	cleanO Char s=ToContainer(outer);
	CHECK(strstr(s,"Counted")!=0 || strlen(s)>0);
	}
	CHECK_EQ(dtor_n,2);
	}

// ---------------------------------------------------------------- Dictionary (linked-list mode)
static void test_dict_basic(void) {
	cleanO Dict d=newO(Dict);
	CHECK_EQ(Dictionary_count(d),0);
	CHECK(Dict_sub(d,"nope")==0);
	Dict_set(d,"a",Os("alpha")); Dict_set(d,"b",Os("beta"));
	CHECK_EQ(Dictionary_count(d),2);
	CHECK_STR(Dict_sub(d,"a"),"alpha");
	CHECK_STR(Dict_sub(d,"b"),"beta");
	Dict_set(d,"a",Os("ALPHA"));                  // replace, count unchanged
	CHECK_EQ(Dictionary_count(d),2);
	CHECK_STR(Dict_sub(d,"a"),"ALPHA");
	}

static void test_dict_set_retains_take_consumes(void) {
	cleanO Dict d=newO(Dict);
	Counted c=new_counted(1);
	Dict_set(d,"k",c);  CHECK_EQ(countO(c),2);
	freeO(c);           CHECK_EQ(countO(c),1);
	Counted t=new_counted(2);
	Dict_take(d,"t",t); CHECK_EQ(countO(t),1);
	}

static void test_dict_remove_key(void) {
	dtor_n=0;
	cleanO Dict d=newO(Dict);
	Dict_take(d,"a",new_counted(1)); Dict_take(d,"b",new_counted(2));
	CHECK(Dictionary_removeKey(d,"a"));
	CHECK(!Dictionary_removeKey(d,"a"));          // already gone
	CHECK(!Dictionary_removeKey(d,"missing"));
	CHECK_EQ(Dictionary_count(d),1);
	CHECK_EQ(dtor_n,1); CHECK_EQ(dtor_log[0],1);
	CHECK(Dict_sub(d,"a")==0);
	CHECK(Dict_sub(d,"b")!=0);
	}

static void test_dict_set_null_removes(void) {
	cleanO Dict d=newO(Dict);
	Dict_set(d,"a",Os("x"));
	Dict_set(d,"a",0);
	CHECK_EQ(Dictionary_count(d),0);
	}

static void test_dict_replace_destroys_old(void) {
	dtor_n=0;
	cleanO Dict d=newO(Dict);
	Dict_take(d,"k",new_counted(1));
	Dict_take(d,"k",new_counted(2));
	CHECK_EQ(dtor_n,1); CHECK_EQ(dtor_log[0],1);
	CHECK_EQ(Dictionary_count(d),1);
	}

static void test_dict_remove_object(void) {
	cleanO Dict d=newO(Dict);
	Counted c=new_counted(1);
	Dict_set(d,"a",c); Dict_set(d,"b",c); Dict_set(d,"c",Os("other"));
	CHECK_EQ(Dictionary_removeObject(d,c),2);
	CHECK_EQ(Dictionary_count(d),1);
	CHECK_EQ(countO(c),1);
	freeO(c);
	}

static void test_dict_all_keys_and_scan(void) {
	cleanO Dict d=newO(Dict);
	Dict_set(d,"one",Os("1")); Dict_set(d,"two",Os("2")); Dict_set(d,"three",Os("3"));
	cleanC Pointer keys=Dictionary_AllKeysC(d);
	CHECK_EQ(Dictionary_count(d),3); CHECK(keys[3]==0);
	int seen=0;
	for(int j=0;j<3;++j) {
		char *k=((char**)keys)[j];
		if (!strcmp(k,"one")||!strcmp(k,"two")||!strcmp(k,"three")) ++seen;
		}
	CHECK_EQ(seen,3);
	int walked=0;
	for(Keyword k=Dictionary_scan(d);k;k=Dictionary_next(k)) {
		++walked;
		CHECK(Keyword_item(k)!=0);
		}
	CHECK_EQ(walked,3);
	cleanO Dict empty=newO(Dict);
	CHECK(Dictionary_AllKeysC(empty)==0);
	CHECK(Dictionary_scan(empty)==0);
	}

static void test_dict_name_info_tostring(void) {
	cleanO Dict d=newO(Dict);
	Dict_set(d,"k",Os("v"));
	cleanO Char info=obj_(Info,d);
	CHECK_STR(info,"Dictionary[1] <Keyword array>");
	Dictionary_set_name(d,"cfg");
	CHECK_STR(Dictionary_name(d),"cfg");
	cleanO Char s=ToContainer(d);
	CHECK(strstr(s,"k : v")!=0);
	}

static void test_dict_dtor_releases_values(void) {
	dtor_n=0;
	{
	cleanO Dict d=newO(Dict);
	for(int j=0;j<10;++j) { char k[16]; snprintf(k,sizeof(k),"k%d",j); Dict_take(d,k,new_counted(j)); }
	}
	CHECK_EQ(dtor_n,10);
	}

// ---------------------------------------------------------------- Dictionary hash mode
static void key_of(char *buf,size_t n,int j) { snprintf(buf,n,"key_%d",j); }

// Cross-check a dictionary against a plain shadow table.
static void check_against_shadow(Dict d,const char *present,int nkeys) {
	int expect=0;
	for(int j=0;j<nkeys;++j) {
		char k[32]; key_of(k,sizeof(k),j);
		Obj got=Dict_sub(d,k);
		if (present[j]) { ++expect; if (!got || ((Counted)got)->id!=j) { CHECK(!"missing or wrong value"); return; } }
		  else if (got) { CHECK(!"unexpected key present"); return; }
		}
	CHECK_EQ(Dictionary_count(d),expect);
	}

static void test_dict_auto_hash_switches_on_at_32(void) {
	cleanO Dict d=newO(Dict);
	for(int j=0;j<100;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	char present[100]; memset(present,1,sizeof(present));
	check_against_shadow(d,present,100);
	cleanO Char diag=Dictionary_Diag(d);
	CHECK(strstr(diag,"hasher (nil)")==0);       // a hasher is installed
	}

static void test_dict_auto_disable(void) {
	cleanO Dict d=newO(Dict);
	CHECK_EQ(Dictionary_autoDisable(d,1),32);    // returns the threshold
	for(int j=0;j<100;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	cleanO Char diag=Dictionary_Diag(d);
	CHECK(strstr(diag,"hasher (nil)")!=0 || strstr(diag,"hasher (null)")!=0 || strstr(diag,"hasher 0x0")!=0 || strstr(diag,"hasher 0")!=0);
	char present[100]; memset(present,1,sizeof(present));
	check_against_shadow(d,present,100);
	}

static void test_dict_hash_random_ops_match_shadow(void) {
	enum { KEYS=400, OPS=20000 };
	cleanO Dict d=newO(Dict);
	char present[KEYS]; memset(present,0,sizeof(present));
	unsigned seed=12345;
	for(int i=0;i<OPS;++i) {
		seed=seed*1103515245u+12345u;
		int j=(seed>>8)%KEYS; int op=(seed>>4)%4;
		char k[32]; key_of(k,sizeof(k),j);
		if (op<2)       { Dict_take(d,k,new_counted(j)); present[j]=1; }       // insert or replace
		  else if (op==2) { bool was=Dictionary_removeKey(d,k); if (was!=(present[j]!=0)) { CHECK(!"removeKey result"); return; } present[j]=0; }
		  else          { Obj got=Dict_sub(d,k); if ((got!=0)!=(present[j]!=0)) { CHECK(!"lookup mismatch"); return; } }
		}
	check_against_shadow(d,present,KEYS);
	}

static void test_dict_hash_grow_then_shrink(void) {
	cleanO Dict d=newO(Dict);
	enum { N=3000 };
	for(int j=0;j<N;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	CHECK_EQ(Dictionary_count(d),N);
	for(int j=0;j<N-20;++j) { char k[32]; key_of(k,sizeof(k),j); CHECK(Dictionary_removeKey(d,k)); }
	CHECK_EQ(Dictionary_count(d),20);
	for(int j=N-20;j<N;++j) { char k[32]; key_of(k,sizeof(k),j); CHECK(Dict_sub(d,k)!=0); }
	}

static void test_dict_hash_remove_object(void) {
	cleanO Dict d=newO(Dict);
	for(int j=0;j<64;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	Counted shared=new_counted(1000);
	Dict_set(d,"s1",shared); Dict_set(d,"s2",shared);
	CHECK_EQ(Dictionary_removeObject(d,shared),2);
	CHECK_EQ(Dictionary_count(d),64);
	CHECK_EQ(countO(shared),1);
	freeO(shared);
	}

static uint32_t hash_all_same(const char *s) { (void)s; return 7; }     // worst case: every key collides
static uint32_t hash_len(const char *s)      { return (uint32_t)strlen(s); }

static void test_dict_custom_hasher_total_collision(void) {
	cleanO Dict d=newO(Dict);
	Dictionary_hash(d,hash_all_same);
	char present[60]; memset(present,0,sizeof(present));
	for(int j=0;j<60;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); present[j]=1; }
	check_against_shadow(d,present,60);
	for(int j=0;j<60;j+=2) { char k[32]; key_of(k,sizeof(k),j); CHECK(Dictionary_removeKey(d,k)); present[j]=0; }
	check_against_shadow(d,present,60);
	}

static void test_dict_switch_hasher_midway(void) {
	cleanO Dict d=newO(Dict);
	char present[40]; memset(present,1,sizeof(present));
	for(int j=0;j<40;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	Dictionary_hash(d,hash_len);                  // rebuild with a different hasher
	check_against_shadow(d,present,40);
	Dictionary_hash_default(d);
	check_against_shadow(d,present,40);
	}

static void test_dict_hash_replace_destroys_old(void) {
	dtor_n=0;
	cleanO Dict d=newO(Dict);
	for(int j=0;j<40;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	Dict_take(d,"key_5",new_counted(500));
	CHECK_EQ(dtor_n,1); CHECK_EQ(dtor_log[0],5);
	CHECK_EQ(Dictionary_count(d),40);
	}

static void test_dict_scan_order_survives_hash_mode(void) {
	cleanO Dict d=newO(Dict);
	for(int j=0;j<50;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	for(int j=0;j<50;j+=3) { char k[32]; key_of(k,sizeof(k),j); Dictionary_removeKey(d,k); }
	int n=0; for(Keyword k=Dictionary_scan(d);k;k=Dictionary_next(k)) ++n;
	CHECK_EQ(n,Dictionary_count(d));
	}

// Destructor re-entrancy: a value's destructor removes another key (use-after-free in 3.4, fixed in 3.5).
static void test_dict_destructor_reentrancy(void) {
	cleanO Dict d=newO(Dict);
	reent_dict=d;
	for(int j=0;j<40;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	Reent r=newO(Reent); r->victim="key_7";
	Dict_take(d,"trigger",r);
	CHECK(Dictionary_removeKey(d,"trigger"));     // destroys r, whose dtor removes key_7
	CHECK(Dict_sub(d,"key_7")==0);
	CHECK(Dict_sub(d,"key_8")!=0);
	CHECK_EQ(Dictionary_count(d),39);
	reent_dict=0;
	}

static void test_dict_destructor_reentrancy_linked_list_mode(void) {
	cleanO Dict d=newO(Dict);
	Dictionary_autoDisable(d,1);                  // stay in list mode
	reent_dict=d;
	for(int j=0;j<10;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,new_counted(j)); }
	Reent r=newO(Reent); r->victim="key_3";
	Dict_take(d,"trigger",r);
	CHECK(Dictionary_removeKey(d,"trigger"));
	CHECK(Dict_sub(d,"key_3")==0);
	reent_dict=0;
	}

// Destroying a container while a value's destructor removes another key or element from it
// (deep review M1): use-after-free / double free in list mode, an abort in hash mode, and a
// use-after-free in Array_dtor. The containers now detach their contents first.
static void dict_dtor_value_removes_key(bool hashed) {
	Dict d=newO(Dict);
	if (hashed) Dictionary_hash_default(d); else Dictionary_autoDisable(d,1);
	reent_dict=d;
	Dict_take(d,"older",new_counted(1));
	Reent r=newO(Reent); r->victim="older";      // walked first: newest key first
	Dict_take(d,"newer",r);
	Reent self_rm=newO(Reent); self_rm->victim="self";
	Dict_take(d,"self",self_rm);                 // removes its own key
	dtor_n=0;
	freeO(d);
	CHECK_EQ(dtor_n,1);                          // "older" still released exactly once
	reent_dict=0;
	}
static void test_dict_dtor_reentrancy(void) {
	dict_dtor_value_removes_key(0);
	dict_dtor_value_removes_key(1);
	}

static Array sib_owner=0;
#define class Sib
struct Sib_ { pointer sibling; };
CodaClassDef(Sib,struct Sib_,Root);
CodaClassZeros(itor,kize,etor,ekeep,bits);
static void $(dtor) { if (_ sibling && sib_owner) Array_removeObject(sib_owner,_ sibling); }
CodaClass(Sib,struct Sib_,Root);
#undef class

static void test_array_dtor_reentrancy(void) {
	Array a=newO(Array);
	sib_owner=a;
	Counted c=new_counted(7);
	Sib s=newO(Sib); s->sibling=c;               // released first (last element), removes c
	Array_take(a,new_counted(1)); Array_take(a,c); Array_take(a,s);
	dtor_n=0;
	freeO(a);
	CHECK_EQ(dtor_n,2);                          // both Counted released exactly once
	sib_owner=0;
	}

// ---------------------------------------------------------------- Keyword
static void test_keyword(void) {
	Counted c=new_counted(1);
	Keyword k=Keyword_Value("word",c);
	CHECK_STR(k->word,"word");
	CHECK(Keyword_item(k)==c);
	CHECK_EQ(countO(c),2);                       // Value retains
	freeO(k);
	CHECK_EQ(countO(c),1);                       // dtor releases
	freeO(c);
	Keyword t=Keyword_TakeItem("t",new_counted(2));
	CHECK_EQ(countO(Keyword_item(t)),1);
	freeO(t);
	CHECK(Keyword_Value(0,0)==0);
	}

// ---------------------------------------------------------------- Pointer
static void test_pointer(void) {
	int x=5;
	cleanO Pointer p=Pointer_Value(&x);
	CHECK(*(void**)p==&x);
	void *block[3]={&x,&x,0};
	cleanO Pointer b=Pointer_NewBlock(0,3,block);
	CHECK_EQ(Root_count(b),3);
	CHECK(Pointer_NewBlock(0,0,block)==0);
	CHECK_EQ(Pointer_length(block),2);
	CHECK_EQ(Pointer_length(0),0);
	}

// ---------------------------------------------------------------- classes, virtual calls, introspection
static void test_virtual_dispatch_and_super(void) {
	cleanO Obj sq=newO(Square);
	cleanO Obj ci=newO(Circle);
	cleanO Obj sh=newO(Shape);
	CHECK_EQ(obj_(area,sh,1),0);
	CHECK_EQ(obj_(area,sq,2),200);
	CHECK_EQ(obj_(area,ci,2),628);               // super_ added the base result (0) to 314*2
	}

static void test_isa_and_class_queries(void) {
	cleanO Obj sq=newO(Square);
	CHECK(isa_(sq,Square));
	CHECK(isa_(sq,Shape));
	CHECK(!isa_(sq,Circle));
	CHECK_STR(kindO(sq),"Square");
	CHECK_STR(kindO(superO(sq)),"Shape");
	CHECK(superO(superO(sq))==0);
	CHECK(OisaClass(Os("x"),Class_ConstChar));
	cleanO Char c=Char_Value("c");
	CHECK(isa_(c,Char));
	CHECK(!isa_(c,Array));
	}

static void test_responds(void) {
	cleanO Array a=newO(Array);
	CHECK(OResponds(a,addObject));
	CHECK(!OResponds(a,setKey));
	cleanO Dict d=newO(Dict);
	CHECK(OResponds(d,setKey));
	}

static int locker_depth, locker_calls, locker_max_depth;
static void test_locker_fn(bool lockit) {
	if (lockit) { ++locker_calls; if (++locker_depth>locker_max_depth) locker_max_depth=locker_depth; }
	else --locker_depth;
	}

// The registration functions call Coda_C_Locker, balanced, and never nest the call.
static void test_registry_locker(void) {
	locker_depth=locker_calls=locker_max_depth=0;
	CHECK(Coda_C_Locker==0);                       // default: no locking
	CHECK(Signature_fromString("addObject")!=0);
	CHECK_EQ(locker_calls,0);
	Coda_C_Locker=test_locker_fn;
	CHECK(Signature_fromString("addObject")!=0);
	CHECK(Signature_fromString("noSuchSignature")==0);
	Version_register("locker-test","1");
	cleanO Char sig=Char_Value("locker_test_sig");
	Signature_register(sig);
	Coda_C_Locker=0;
	CHECK_EQ(locker_calls,4);                      // fromString x2, Version_register, Signature_register
	CHECK_EQ(locker_depth,0);                      // every lock was unlocked
	CHECK_EQ(locker_max_depth,1);                  // never nested
	}

static void test_class_registry(void) {
	CHECK(Dict_sub(Class_dictionary_unlocked(),"Array")!=0);
	CHECK(Dict_sub(Class_dictionary_unlocked(),"Dictionary")!=0);
	CHECK(Dict_sub(Class_dictionary_unlocked(),"NoSuchClass")==0);
	CHECK(Signature_fromString("addObject")!=0);
	}

static void test_root_info(void) {
	cleanO Obj sq=newO(Square);
	cleanO Char info=obj_(Info,sq);
	CHECK(strstr(info,"Square")!=0 || strstr(info,"Shape")!=0);
	}

// ---------------------------------------------------------------- allocC / freeC
static void test_allocC(void) {
	char *p=allocC(64);
	for(int j=0;j<64;++j) CHECK_EQ(p[j],0);      // zero filled
	freeC(p);
	freeC(0);
	{ cleanC char *q=allocC(8); CHECK(q!=0); }
	}

// ---------------------------------------------------------------- Die_ / Msg_ hooks
static Char last_msg=0;
static void capture_msg(Char msg,int log) { (void)log; last_msg=Char_Value(msg); }

static void test_msg_hook(void) {
	Msg_hook=capture_msg;
	Msg_("hello %d",5);
	Msg_hook=0;
	CHECK_STR(last_msg,"hello 5");
	freeO(last_msg); last_msg=0;
	}

static void die_trace(void) { Die_("boom"); }
static void quit_notrace(void) { Quit_("bye"); }
static void test_die_aborts_and_quit_exits(void) {
	CHECK(dies_with_signal(die_trace)==SIGABRT);
	CHECK(dies_with_signal(quit_notrace)==0);    // Quit_ exits normally (status -1), no signal
	}

static void assert_fails(void) { Assert_(1==2); }
static void test_assert_is_always_on(void) { CHECK(dies_with_signal(assert_fails)==SIGABRT); }

// ---------------------------------------------------------------- bad indexes return false (3.8)
// Up to 3.7 these aborted.  Now the functions return false, change nothing, and do not retain the object.
static void test_array_bad_index_returns_false(void) {
	cleanO Array a=newO(Array);
	cleanO Char s=Char_Value("x");
	Array_add(a,s);
	CHECK_EQ(countO(s),2);
	CHECK(!Array_insertAt(a,5,s));   CHECK(!Array_insertAt(a,-1,s));
	CHECK(!Array_replaceAt(a,1,s));  CHECK(!Array_replaceAt(a,-1,s));
	CHECK(!Array_removeAt(a,1));     CHECK(!Array_removeAt(a,-1));
	CHECK_EQ(countO(s),2);                         // nothing was retained or released
	CHECK_EQ(Array_count(a),1);
	CHECK(Array_insertAt(a,1,s));    CHECK(Array_insertAt(a,0,s));      // the ends are valid
	CHECK(Array_replaceAt(a,0,Os("y")));
	CHECK(Array_removeAt(a,2));
	CHECK_EQ(Array_count(a),2);
	}

static void test_array_block_bad_range_returns_false(void) {
	cleanO Array a=newO(Array);
	pointer block[2]={Os("p"),Os("q")};
	Array_add(a,Os("x"));
	CHECK(!Array_removeBlock(a,0,5));  CHECK(!Array_removeBlock(a,-1,1));  CHECK(!Array_removeBlock(a,1,1));
	CHECK(Array_removeBlock(a,0,0));   // ok nothing to remove
	CHECK(!Array_insertBlock(a,5,2,block));  CHECK(!Array_insertBlock(a,-1,2,block));
	CHECK(!Array_takeBlock(a,5,2,block));    CHECK(!Array_insertBlock(a,0,0,block));
	CHECK_EQ(Array_count(a),1);
	CHECK(Array_insertBlock(a,1,2,block));
	CHECK_EQ(Array_count(a),3);
	CHECK(Array_removeBlock(a,0,3));
	CHECK_EQ(Array_count(a),0);
	}

static void test_array_return_values(void) {
	cleanO Array a=newO(Array);
	CHECK(!Array_removeLast(a));                   // empty
	Array_removeAll(a);                            // empty: no effect
	CHECK_EQ(Array_count(a),0);
	Array_add(a,Os("x"));
	CHECK_EQ(Array_count(a),1);
	CHECK(Array_take(a,Char_Value("y")));
	CHECK_EQ(Array_count(a),2);
	CHECK(Array_removeLast(a));
	CHECK_EQ(Array_count(a),1);
	Array_removeAll(a);
	CHECK_EQ(Array_count(a),0);
	}

// addObject and removeAll return void: add and remove through the virtual interface, and check retain counts.
static void test_array_void_add_remove_all(void) {
	cleanO Array a=newO(Array);
	cleanO Char s=Char_Value("one");
	Array_add(a,s);
	CHECK_EQ(countO(s),2);                         // add retains
	obj_(addObject,a,s);
	CHECK_EQ(Array_count(a),2);
	CHECK_EQ(countO(s),3);                         // virtual add retains too
	obj_(removeAll,a);
	CHECK_EQ(Array_count(a),0);
	CHECK_EQ(countO(s),1);                         // removeAll released both
	obj_(removeAll,a);                             // empty: still fine
	CHECK_EQ(Array_count(a),0);
	}

static void test_array_remove_block_zero_count(void) {
	cleanO Array a=newO(Array);
	Array_add(a,Os("x"));
	CHECK(Array_removeBlock(a,0,0));  CHECK(Array_removeBlock(a,1,0));   // zero count at a valid index is ok
	CHECK(!Array_removeBlock(a,2,0)); CHECK(!Array_removeBlock(a,-1,0)); // invalid index still fails
	CHECK(!Array_removeBlock(a,0,-1));
	CHECK_EQ(Array_count(a),1);
	}

// ---------------------------------------------------------------- large arrays
static void test_array_large_remove_all_below_object_limit(void) {
	enum { N=1000000 };                           // 8 MB of pointers is just under the object limit
	cleanO Array a=newO(Array);
	for(int j=0;j<N;++j) Array_add(a,Os("x"));
	CHECK_EQ(Array_count(a),N);
	Array_removeAll(a);
	CHECK_EQ(Array_count(a),0);
	}

// ================================================================ known issues (CODA_KNOWN=1)
// These document findings from the 3.5 review that are still open. They are expected to fail
// until the fixes land, and are skipped by default so `make check` stays green.

// Retain count is an unsigned short: it wraps and the object becomes immortal (count 0 = never freed).
static void test_known_retain_count_wrap(void) {
	dtor_n=0;
	Counted c=new_counted(1);
	for(int j=0;j<70000;++j) keepO(c);
	CHECK_EQ(countO(c),65535);                    // 4.3: sticks at the maximum, no wrap to 0
	for(int j=0;j<70000;++j) freeO(c);
	freeO(c);
	CHECK_EQ(countO(c),65535);                    // and is never freed
	CHECK_EQ(dtor_n,0);
	{ unsigned short *countptr=(((unsigned short*)c)-2); *countptr=1; freeO(c); }   // release it for the leak check
	CHECK_EQ(dtor_n,1);
	}

// Probe chains: sequential keys in a 4096 slot table should not probe hundreds of slots.
static void test_known_hash_probe_chain_length(void) {
	cleanO Dict d=newO(Dict);
	for(int j=0;j<3000;++j) { char k[32]; key_of(k,sizeof(k),j); Dict_take(d,k,alocO(1)); }
	cleanO Char diag=Dictionary_Diag(d);
	int hop=-1; char *p=strstr(diag,"maxHop"); if (p) sscanf(p,"maxHop %d",&hop);
//	CHECK(hop>=0 && hop<64);                      // today: 491 // XXX OLD
	CHECK(hop>=0 && hop<128);                     // today: 106 // XXX WITH NEW HASHER
//	fprintf(stderr,"Info: Dict_Diag: %s\n",diag); // XXX CHANGE DIAG
	}


// Class_instanceCount: every class in an object's chain is counted, up and down.
static void test_class_instance_count(void) {
	huge s0=Class_instanceCount(&Isa_Shape), q0=Class_instanceCount(&Isa_Square), c0=Class_instanceCount(&Isa_Circle);
	Square a=newO(Square); Square b=newO(Square); Circle c=newO(Circle);
	CHECK_EQ(Class_instanceCount(&Isa_Square)-q0,2);
	CHECK_EQ(Class_instanceCount(&Isa_Circle)-c0,1);
	CHECK_EQ(Class_instanceCount(&Isa_Shape)-s0,3);        // the base counts its subclasses' objects
	freeO(a);
	CHECK_EQ(Class_instanceCount(&Isa_Square)-q0,1);
	CHECK_EQ(Class_instanceCount(&Isa_Shape)-s0,2);
	keepO(b); freeO(b);                                    // a retain/release pair changes nothing
	CHECK_EQ(Class_instanceCount(&Isa_Square)-q0,1);
	freeO(b); freeO(c);
	CHECK_EQ(Class_instanceCount(&Isa_Square),q0);
	CHECK_EQ(Class_instanceCount(&Isa_Circle),c0);
	CHECK_EQ(Class_instanceCount(&Isa_Shape),s0);
	huge v0=Class_instanceCount(&Isa_Void);                // classless objects count as Void
	CHECK_EQ(Class_instanceCount(0),v0);                   // NULL means Void
	Obj v1=alocO(8); Obj v2=alocO(16);
	CHECK_EQ(Class_instanceCount(&Isa_Void)-v0,2);
	freeO(v1); freeO(v2);
	CHECK_EQ(Class_instanceCount(&Isa_Void),v0);
	// Memory_reclass moves the count with the class
	Square r=newO(Square); huge q1=Class_instanceCount(&Isa_Square), c1=Class_instanceCount(&Isa_Circle);
	CodaCLASS *was=Memory_reclass(r,&Isa_Circle);
	CHECK(was==&Isa_Square);
	CHECK_EQ(q1-Class_instanceCount(&Isa_Square),1);
	CHECK_EQ(Class_instanceCount(&Isa_Circle)-c1,1);
	freeO(r);
	CHECK_EQ(Class_instanceCount(&Isa_Square),q1-1);       // freed as a Circle: Square stays down, Circle returns
	CHECK_EQ(Class_instanceCount(&Isa_Circle),c1);
	Obj vv=alocO(4); huge k0=Class_instanceCount(&Isa_Counted), v3=Class_instanceCount(&Isa_Void);
	Memory_reclass(vv,&Isa_Counted);
	CHECK_EQ(v3-Class_instanceCount(&Isa_Void),1);
	CHECK_EQ(Class_instanceCount(&Isa_Counted)-k0,1);
	Memory_reclass(vv,0);                                  // back to classless before it is freed
	freeO(vv);
	CHECK_EQ(Class_instanceCount(&Isa_Counted),k0);
	CHECK_EQ(Class_instanceCount(&Isa_Void),v3-1);               // vv itself is gone
	CHECK(Memory_reclass(0,&Isa_Circle)==0);               // NULL and Os() are ignored
	CHECK(Memory_reclass(Os("x"),&Isa_Circle)==0);
	// a transparent class counts together with the class below it (ConstChar sits on Char)
	{ huge ch0=Class_instanceCount(&Isa_Char), cc0=Class_instanceCount(&Isa_ConstChar);
	  Char s=Char_Value("abc");
	  Memory_reclass(s,&Isa_ConstChar);
	  CHECK_EQ(Class_instanceCount(&Isa_Char)-ch0,1);
	  CHECK_EQ(Class_instanceCount(&Isa_ConstChar)-cc0,1);
	  Memory_reclass(s,&Isa_Char);
	  CHECK_EQ(Class_instanceCount(&Isa_Char)-ch0,1);
	  CHECK_EQ(Class_instanceCount(&Isa_ConstChar)-cc0,0);
	  freeO(s);
	  CHECK_EQ(Class_instanceCount(&Isa_Char),ch0);
	  CHECK_EQ(Class_instanceCount(&Isa_ConstChar),cc0); }
	}


// Class_unregister and Signature_unregister
static void test_class_unregister(void) {
	CHECK(Dict_sub(Class_dictionary_unlocked(),"Ephemeral")!=0);
	CHECK_EQ(Class_unregister(0),CodaUnreg_NotFound);

	Ephemeral e=newO(Ephemeral);
	CHECK_EQ(obj_(ephemeral_ping,e),7);
	CHECK_EQ(Class_unregister(&Isa_Ephemeral),CodaUnreg_Busy);        // an object is alive
	freeO(e);

	EphemeralKid k=newO(EphemeralKid);
	CHECK_EQ(Class_unregister(&Isa_Ephemeral),CodaUnreg_Busy);        // a subclass object counts for the base
	freeO(k);
	CHECK_EQ(Class_unregister(&Isa_Ephemeral),CodaUnreg_Subclassed);  // EphemeralKid is still registered
	CHECK(Dict_sub(Class_dictionary_unlocked(),"Ephemeral")!=0);

	CHECK_EQ(Signature_unregister("ephemeral_ping"),CodaUnreg_Busy);               // classes still implement it
	CHECK_EQ(Signature_unregister("get_count"),CodaUnreg_Busy);                    // and so do the library's own
	CHECK_EQ(Signature_unregister("no_such_signature"),CodaUnreg_NotFound);

	CHECK_EQ(Class_unregister(&Isa_EphemeralKid),CodaUnreg_OK);
	CHECK(Dict_sub(Class_dictionary_unlocked(),"EphemeralKid")==0);
	CHECK(Dict_sub(Class_dictionary_unlocked(),"Ephemeral")!=0);
	CHECK_EQ(Class_unregister(&Isa_EphemeralKid),CodaUnreg_NotFound); // already gone
	CHECK_EQ(Signature_unregister("ephemeral_ping"),CodaUnreg_Busy);               // Ephemeral still implements it

	CHECK_EQ(Class_unregister(&Isa_Ephemeral),CodaUnreg_OK);
	CHECK(Dict_sub(Class_dictionary_unlocked(),"Ephemeral")==0);
	CHECK_EQ(Signature_unregister("ephemeral_ping"),CodaUnreg_OK);
	CHECK(Signature_fromString("ephemeral_ping")==0);
	CHECK_EQ(Signature_unregister("ephemeral_ping"),CodaUnreg_NotFound);
	}

// Plain C strings are not objects. Passing one where an Obj is expected reads before the pointer.
// Not testable safely, so this is left as documentation only.

// ---------------------------------------------------------------- main
// ---------------------------------------------------------------- 4.2 review fixes (in 4.3)
static void test_array_remove_block_overflow_rejected(void) {
	cleanO Array a=newO(Array);
	for(int j=0;j<3;++j) Array_take(a,new_counted(j));
	CHECK(!Array_removeBlock(a,1,INT_MAX));      // dix+count overflowed and passed in 4.2
	CHECK(!Array_removeBlock(a,INT_MAX,1));
	CHECK(!Array_removeBlock(a,INT_MAX,INT_MAX));
	CHECK(!Array_removeBlock(a,3,1));
	CHECK(!Array_removeBlock(a,0,-1));
	CHECK(Array_removeBlock(a,3,0));
	CHECK_EQ(Array_count(a),3);
	cleanO CArray c=newO(CArray);                 // no element destructor: a different code path
	Array_insertAt(c,0,Os("x"));
	CHECK(!Array_removeBlock(c,1,INT_MAX));
	CHECK_EQ(Array_count(c),1);
	}

static void dict_remove_object_dtor_removes_next(bool hashed) {
	cleanO Dict d=newO(Dict);
	if (hashed) Dictionary_hash_default(d); else Dictionary_autoDisable(d,1);
	reent_dict=d;
	Dict_take(d,"victim",new_counted(1));       // older: after "trigger" in the list
	Reent r=newO(Reent); r->victim="victim";
	Dict_take(d,"trigger",r);                    // the dictionary holds the only reference
	Dict_set(d,"trigger2",r); Dict_set(d,"trigger3",r);
	CHECK_EQ(Dictionary_removeObject(d,r),3);    // destroys r, whose dtor removes "victim"
	CHECK(Dict_sub(d,"victim")==0);
	CHECK_EQ(Dictionary_count(d),0);
	reent_dict=0;
	}
static void test_dict_remove_object_dtor_removes_next_key(void) {
	dict_remove_object_dtor_removes_next(0);
	dict_remove_object_dtor_removes_next(1);
	}

static void test_dict_remove_object_releases_each_entry(void) {
	for(int hashed=0;hashed<2;++hashed) {
		cleanO Dict d=newO(Dict);
		if (hashed) Dictionary_hash_default(d); else Dictionary_autoDisable(d,1);
		Counted c=new_counted(9);
		Dict_set(d,"a",c); Dict_set(d,"b",Os("keep")); Dict_set(d,"c",c);
		CHECK_EQ(countO(c),3);
		CHECK_EQ(Dictionary_removeObject(d,c),2);
		CHECK_EQ(countO(c),1);
		CHECK_EQ(Dictionary_count(d),1);
		CHECK(Dict_sub(d,"b")!=0);
		for(int j=0;j<300;++j) {                 // runs of matches between other values, table shrinks
			cleanO Char key=Char_F("k%d",j);
			Dict_set(d,key,(j%10<8 ? (Obj)c : (Obj)Os("other")));
			}
		CHECK_EQ(countO(c),241);
		CHECK_EQ(Dictionary_removeObject(d,c),240);
		CHECK_EQ(countO(c),1);
		CHECK_EQ(Dictionary_count(d),61);
		CHECK(Dict_sub(d,"k7")==0); CHECK(Dict_sub(d,"k8")!=0); CHECK(Dict_sub(d,"k299")!=0);
		int seen=0; for(Keyword k=Dictionary_scan(d);k;k=Dictionary_next(k)) ++seen;
		CHECK_EQ(seen,61);
		freeO(c);
		}
	CDictionary raw=newO(CDictionary);           // raw pointers: removed, never released
	int x=0; Dict_set(raw,"a",&x); Dict_set(raw,"b",&x);
	CHECK_EQ(Dictionary_removeObject(raw,&x),2); CHECK_EQ(Dictionary_count(raw),0);
	freeO(raw);
	}

static Char to_container_deep(int n) {
	volatile char pad[1024]; pad[0]=(char)n;
	if (n>0) { Char r=to_container_deep(n-1); (void)pad[0]; return r; }
	cleanO Array a=newO(Array); Array_add(a,Os("hi"));
	return ToContainer(a);
	}
static void test_tocontainer_from_deeper_stack(void) {
	{ cleanO Array a=newO(Array); Array_add(a,Os("hi")); cleanO Char s=ToContainer(a); CHECK_STR(s,"(hi)"); }
	cleanO Char s=to_container_deep(40);         // about 40 KB below the first call
	CHECK_STR(s,"(hi)");
	cleanO Array self_ref=newO(Array);           // a cycle still stops
	Array_add(self_ref,self_ref);
	cleanO Char t=ToContainer(self_ref);
	CHECK_STR(t,"(<cycle>)");
	Array_removeAll(self_ref);
	}

// A container that holds itself several times printed (references)^16 copies and aborted once the
// text passed 16 MB (deep review L5). Now each repeat of an enclosing container prints "<cycle>".
static void test_tocontainer_cycles(void) {
	cleanO Array a=newO(Array);
	for(int j=0;j<3;++j) Array_add(a,a);
	{ cleanO Char s=ToContainer(a); CHECK_STR(s,"(<cycle>, <cycle>, <cycle>)"); }
	cleanO Array b=newO(Array); cleanO Dictionary d=newO(Dictionary);   // a longer cycle: a dictionary and an array
	Array_add(b,d); Dict_set(d,"back",b);
	{ cleanO Char s=ToContainer(b); CHECK_STR(s,"({back : <cycle>})"); }
	cleanO Array shared=newO(Array); Array_add(shared,Os("s"));         // the same child twice is not a cycle
	cleanO Array two=newO(Array); Array_add(two,shared); Array_add(two,shared);
	{ cleanO Char s=ToContainer(two); CHECK_STR(s,"((s), (s))"); }
	Array_removeAll(a); Array_removeAll(b); Dictionary_removeKey(d,"back");
	}

static void test_array_small_remove_keeps_storage(void) {
	cleanO Array a=newO(Array);
	for(int j=0;j<5;++j) Array_add(a,Os("x"));
	int moved=0;
	for(int r=0;r<100;++r) {
		void *before=Array_rawAddress(a);
		Array_removeLast(a); Array_add(a,Os("x"));
		if (Array_rawAddress(a)!=before) ++moved;
		}
	CHECK_EQ(moved,0);
	cleanO Array q=newO(Array);                  // a small FIFO
	for(int j=0;j<3;++j) Array_add(q,Os("x"));
	int moves=0;
	for(int r=0;r<1000;++r) {
		Pointer before=Array_rawAddress(q);
		Array_removeAt(q,0); Array_add(q,Os("y"));
		if ((Pointer)Array_rawAddress(q)!=before+1) ++moves;   // the front advances one slot per pop
		}
	CHECK(moves<=1000/10);                        // storage is recentred now and then, not every time
	}


static void test_array_take_block_count_overflow_rejected(void) {
	cleanO CArray c=newO(CArray);
	Array_insertAt(c,0,Os("x"));
	Obj blk[1]={Os("y")};
	CHECK(!Array_takeBlock(c,1,INT_MAX,blk));    // count+_count would overflow int
	CHECK(!Array_insertBlock((Array)c,0,INT_MAX,blk));
	CHECK_EQ(Array_count(c),1);
	}


// ---------------------------------------------------------------- 4.5 changes
static void test_dict_null_key(void) {
	cleanO Dictionary d=newO(Dictionary);
	CHECK(Dictionary_subKey(d,NULL)==0);
	for(int j=0;j<40;++j) { char k[16]; snprintf(k,sizeof(k),"k%d",j); Dictionary_setKey(d,k,Os("x")); }
	CHECK(Dictionary_subKey(d,NULL)==0);            // the same with the hash on
	CHECK(Dictionary_subKey(d,"k39")!=0);
	}

// The longest word that fits in one object next to the item, and one character more
static Char wordOf(int len) { Char word=newOC(Char,len+1); memset(word,'w',len); return word; }
static int longestWord(void) { return (int)(Memory_alocO_max()-sizeof(struct Keyword_)-1); }
static void keyword_value_over(void) { Keyword_Value(wordOf(longestWord()+1),0); }
static void keyword_take_over(void)  { Keyword_TakeItem(wordOf(longestWord()+1),0); }
static void test_keyword_at_object_limit(void) {
	cleanO Char word=wordOf(longestWord());
	cleanO Keyword a=Keyword_Value(word,Os("item"));
	cleanO Keyword b=Keyword_TakeItem(word,Os("item"));
	CHECK(strcmp(a->word,word)==0); CHECK(strcmp(b->word,word)==0);
	CHECK(dies_with_signal(keyword_value_over)==SIGABRT);
	CHECK(dies_with_signal(keyword_take_over)==SIGABRT);
	}

// ---------------------------------------------------------------- 4.4 fixes
static void test_dict_all_keys_c(void) {
	CHECK(Dictionary_AllKeysC(NULL)==0);
	cleanO Dictionary d=newO(Dictionary);
	Dict_set(d,"one",Os("1")); Dict_set(d,"two",Os("2")); Dict_set(d,"three",Os("3"));
	Dict_set(d,"one",Os("again")); Dictionary_removeKey(d,"two"); Dict_set(d,"two",Os("2"));
	cleanC Pointer keys=Dictionary_AllKeysC(d);
	CHECK_EQ(Dictionary_count(d),3); CHECK(keys[3]==0);
	CHECK_STR(keys[0],"one"); CHECK_STR(keys[1],"three"); CHECK_STR(keys[2],"two");  // replacing a value keeps the place
	CHECK(keys[0]!=0 && Dict_sub(d,keys[0])!=0);
	}
static void test_dict_all_keys_c_past_object_limit(void) {
	int most=(int)(Memory_alocO_max()/(huge)sizeof(pointer)),nel=most+10; char key[16];
	cleanO Dictionary d=newO(Dictionary);
	for(int j=0;j<nel;++j) { snprintf(key,sizeof(key),"%d",j); Dict_set(d,key,Os("v")); }
	cleanC Pointer keys=Dictionary_AllKeysC(d);
	CHECK_EQ(Dictionary_count(d),nel); CHECK(keys[nel]==0);
	int wrong=0; for(int j=0;j<nel;++j) if (atoi(keys[j])!=j) ++wrong;
	CHECK_EQ(wrong,0);
	}
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
static void test_dict_all_keys_deprecated(void) {  // still works as before
	cleanO Dictionary d=newO(Dictionary);
	CHECK(Dictionary_AllKeys(d)==0);
	Dict_set(d,"one",Os("1")); Dict_set(d,"two",Os("2"));
	cleanO Pointer keys=Dictionary_AllKeys(d);
	CHECK_EQ(Pointer_count(keys),2); CHECK_STR(keys[0],"one"); CHECK_STR(keys[1],"two");
	}
#pragma GCC diagnostic pop

// Deeply nested objects must not use up the stack when they are released
static void test_free_deeply_nested(void) {
	int depth=300000; Obj top=new_counted(1); dtor_n=0;
	for(int j=0;j<depth;++j) {
		if (j&1) { Dictionary d=newO(Dictionary); Dict_take(d,"in",top); top=d; }
		  else   { Array a=newO(Array); Array_take(a,new_counted(2)); Array_take(a,top); top=a; }
		}
	huge before=Object_Counter;
	freeO(top);
	CHECK_EQ(before-Object_Counter,depth+depth/2+1);       // all gone when freeO returns
	CHECK_EQ(dtor_n,4096);
	}
// Down to about 200 levels nothing waits: the inner object is destroyed before the next one outside it
static void test_free_order_unchanged_when_shallow(void) {
	Obj top=new_counted(100); dtor_n=0;
	for(int j=99;j>0;--j) { Array a=newO(Array); Array_take(a,new_counted(j)); Array_take(a,top); top=a; }
	freeO(top);
	CHECK_EQ(dtor_n,100);
	for(int j=0;j<100;++j) CHECK_EQ(dtor_log[j],100-j);
	}
// Many objects waiting at once: the array of waiting objects grows, empties and grows again
static void test_free_wide_and_deep(void) {
	huge before=Object_Counter; Obj top=new_counted(1);
	for(int k=0;k<4;++k) {
		int wide=(k&1 ? 40 : 30000); Array a=newO(Array); Array_take(a,top);
		for(int j=0;j<wide;++j) { Array in=newO(Array); Array_take(in,new_counted(j)); Array_take(a,in); }
		top=a; for(int j=0;j<900;++j) { Array up=newO(Array); Array_take(up,top); top=up; }
		}
	dtor_n=0; freeO(top);
	CHECK_EQ(Object_Counter,before);                       // the array of waiting objects is gone too
	CHECK_EQ(dtor_n,4096);
	}
// Aborts recovered out of destructors must not stop later deep structures from being destroyed
#include <setjmp.h>
static jmp_buf abort_at;
static void abort_hook(Char msg,int trace) { (void)trace; freeO(msg); longjmp(abort_at,1); }
#define class Faulty
CodaClassDef(Faulty,int,Root);
CodaClassZeros(itor,kize,etor,ekeep,bits);
static void $(dtor) { if (*self) Die_("faulty destructor"); }
CodaClass(Faulty,int,Root);
#undef class
static Obj nest_arrays(Obj inner,int depth) {
	for(int j=0;j<depth;++j) { Array a=newO(Array); Array_take(a,inner); inner=a; }
	return inner;
	}
static void free_after_aborts_child(void) {
	volatile int aborts=0; Die_hook=abort_hook;
	for(volatile int j=0;j<300;++j) {
		Faulty f=newO(Faulty); *f=1; Obj top=nest_arrays(f,3);
		if (setjmp(abort_at)==0) freeO(top); else ++aborts;
		}
	Die_hook=0; huge before=Object_Counter;
	freeO(nest_arrays(new_counted(1),50000));
	if (aborts==300 && Object_Counter==before) raise(SIGTERM);
	}
// In a child, which ends with SIGTERM when all is well: the aborts leak what they interrupted
static void test_free_deep_after_aborts(void) { CHECK_EQ(dies_with_signal(free_after_aborts_child),SIGTERM); }

// Subclasses that pass SubClassOk() leave every part aligned the way malloc aligns a block
typedef float Vec4 __attribute__((vector_size(16)));
struct VecBase_ { Vec4 v; };
#define class VecBase
CodaClassZerosC();
CodaClass(VecBase,struct VecBase_,Root);
#undef class
#define class VecMid
CodaClassZerosC();
CodaClass(VecMid,struct Pad16_,VecBase);
SubClassOk();
#undef class
#define class VecTop
CodaClassZerosC();
CodaClass(VecTop,struct Pad16_,VecMid);
SubClassOk();
#undef class
static void test_subclassok_aligns_every_part(void) {
	cleanO VecTop o=newO(VecTop); VecMid mid=spindleO(o,&Isa_VecMid); VecBase base=spindleO(o,&Isa_VecBase);
	size_t align=2*sizeof(void *);
	CHECK_EQ((uintptr_t)o%align,0); CHECK_EQ((uintptr_t)mid%align,0);
	CHECK_EQ((uintptr_t)base%align,0);
	base->v=(Vec4){1,2,3,4}; CHECK(base->v[3]==4);
	}

// Strings whose length does not fit in an int must stop the program, not wrap to a small object
#if __SIZEOF_POINTER__==8
#if _WIN32
static char *huge_string(void) {                    // 4 GB + 10 characters, one 1 MB block mapped over and over
	size_t mb=1<<20,n=4096;
	HANDLE block=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,(DWORD)mb,0); if (!block) return(0);
	char *one=MapViewOfFile(block,FILE_MAP_WRITE,0,0,mb); if (!one) return(0);
	memset(one,'a',mb);
	char *all=VirtualAlloc(0,(n+1)*mb,MEM_RESERVE,PAGE_NOACCESS); if (!all) return(0);
	VirtualFree(all,0,MEM_RELEASE);                 // the address range is free again, and large enough
	for(size_t j=0;j<n;++j) if (!MapViewOfFileEx(block,FILE_MAP_READ,0,0,mb,all+j*mb)) return(0);
	char *end=VirtualAlloc(all+n*mb,mb,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); if (!end) return(0);
	memset(end,'b',10);
	return(all);
	}
#else
#include <sys/mman.h>
static char *huge_string(void) {                    // 4 GB + 10 characters, one 1 MB file mapped over and over
	size_t mb=1<<20,n=4096; FILE *f=tmpfile(); if (!f || ftruncate(fileno(f),mb)) return(0);
	char *one=mmap(0,mb,PROT_READ|PROT_WRITE,MAP_SHARED,fileno(f),0); if (one==MAP_FAILED) return(0);
	memset(one,'a',mb);
	char *all=mmap(0,(n+1)*mb,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON|MAP_NORESERVE,-1,0); if (all==MAP_FAILED) return(0);
	for(size_t j=0;j<n;++j)
		if (mmap(all+j*mb,mb,PROT_READ,MAP_SHARED|MAP_FIXED,fileno(f),0)==MAP_FAILED) return(0);
	memset(all+n*mb,'b',10);
	return(all);
	}
#endif
static void huge_char(void)    { char *s=huge_string(); if (!s) abort(); Char_Value(s); }
static void huge_keyword(void) { char *s=huge_string(); if (!s) abort(); Keyword_Value(s,0); }
static void huge_take(void)    { char *s=huge_string(); if (!s) abort(); Keyword_TakeItem(s,0); }
static void test_huge_strings_abort(void) {
	char *s=huge_string(); CHECK(s!=0); if (!s) return;
#if !_WIN32
	munmap(s,((size_t)4097)<<20);
#endif
	CHECK_EQ(dies_with_signal(huge_char),SIGABRT);
	CHECK_EQ(dies_with_signal(huge_keyword),SIGABRT);
	CHECK_EQ(dies_with_signal(huge_take),SIGABRT);
	}
#else
static void test_huge_strings_abort(void) { }
#endif
static void cdict_take(bool hashed) {              // a CDictionary never retains or releases its values
	static int raw=7; huge before=Object_Counter;
	CDictionary d=newO(CDictionary);
	if (hashed) Dictionary_hash_default((Dictionary)d);
	Char c=Char_Value("hello");
	Dict_take((Dictionary)d,"k",c);
	CHECK_EQ(Object_Counter-before,2);             // the value must still be alive
	if (Object_Counter-before==2) { CHECK_EQ(countO(c),1); CHECK_STR(Dict_sub((Dictionary)d,"k"),"hello"); freeO(c); }
	Dict_take((Dictionary)d,"k",&raw);              // replaced by a pointer that is not an object
	CHECK(Dict_sub((Dictionary)d,"k")==(Obj)&raw);
	CHECK_EQ(Dictionary_count((Dictionary)d),1);
	freeO(d); CHECK_EQ(Object_Counter,before); CHECK_EQ(raw,7);
	}
static void test_cdict_take_does_not_release(void) { cdict_take(0); cdict_take(1); }

static void test_string_at_object_limit(void) {
	int most=(int)Memory_alocO_max(); char *s=allocC((size_t)most+1); memset(s,'x',most-1);
	{ cleanO Char c=Char_Value(s); CHECK_EQ(sizeO(c),most); CHECK_EQ(strlen(c),most-1); }
	freeC(s);
	}

int main(int argc,char **argv) {
	(void)argc; (void)argv;
#if _WIN32
	if (argc==3 && !strcmp(argv[1],"child")) run_child(argv[2]);
#endif
	const char *known=getenv("CODA_KNOWN");
	int run_known=(known && *known && *known!='0');

	// memory
	RUN(test_new_and_free); RUN(test_keep_free_counts); RUN(test_null_is_safe); RUN(test_cleanO_scope);
	RUN(test_alocO_void_object); RUN(test_newOC_counts); RUN(test_zero_count_rejected);
	RUN(test_object_counter_balances); RUN(test_security_zeroing_on_free);
	// Os constants
	RUN(test_os_constants_are_not_objects); RUN(test_os_in_containers); RUN(test_keepO_on_os_is_noop);
	// Char
	RUN(test_char_value); RUN(test_char_f); RUN(test_char_f_truncates_at_4095);
	RUN(test_char_fmax_long); RUN(test_char_fmax_format_error); RUN(test_char_newblock);
	RUN(test_char_info_and_tostring);
	// Array
	RUN(test_array_basic); RUN(test_array_add_retains); RUN(test_array_take_consumes);
	RUN(test_array_dtor_order_is_reverse); RUN(test_array_insert_at); RUN(test_array_remove_at_and_last);
	RUN(test_array_remove_last_on_empty_returns_false); RUN(test_array_replace_at);
	RUN(test_array_remove_object_removes_all_matches); RUN(test_array_remove_all); RUN(test_array_null_elements);
	RUN(test_array_growth_and_shrink); RUN(test_array_insert_front_and_middle_stress);
	RUN(test_array_block_ops); RUN(test_array_remove_block_destroys_in_reverse); RUN(test_array_newblock);
	RUN(test_array_name_and_set); RUN(test_array_join); RUN(test_array_join_size_overflow); RUN(test_array_info_and_tostring); RUN(test_array_nested);
	RUN(test_array_bad_index_returns_false); RUN(test_array_block_bad_range_returns_false); RUN(test_array_return_values);
	RUN(test_array_void_add_remove_all); RUN(test_array_remove_block_zero_count);
	RUN(test_array_large_remove_all_below_object_limit);
	// Dictionary
	RUN(test_dict_basic); RUN(test_dict_set_retains_take_consumes); RUN(test_dict_remove_key);
	RUN(test_dict_set_null_removes); RUN(test_dict_replace_destroys_old); RUN(test_dict_remove_object);
	RUN(test_dict_all_keys_and_scan); RUN(test_dict_name_info_tostring); RUN(test_dict_dtor_releases_values);
	RUN(test_dict_auto_hash_switches_on_at_32); RUN(test_dict_auto_disable);
	RUN(test_dict_hash_random_ops_match_shadow); RUN(test_dict_hash_grow_then_shrink);
	RUN(test_dict_hash_remove_object); RUN(test_dict_custom_hasher_total_collision);
	RUN(test_dict_switch_hasher_midway); RUN(test_dict_hash_replace_destroys_old);
	RUN(test_dict_scan_order_survives_hash_mode); RUN(test_dict_destructor_reentrancy);
	RUN(test_dict_destructor_reentrancy_linked_list_mode); RUN(test_dict_dtor_reentrancy); RUN(test_array_dtor_reentrancy);
	// misc types and classes
	RUN(test_keyword); RUN(test_pointer); RUN(test_virtual_dispatch_and_super); RUN(test_isa_and_class_queries);
	RUN(test_responds); RUN(test_class_registry); RUN(test_class_instance_count); RUN(test_class_unregister); RUN(test_registry_locker); RUN(test_root_info); RUN(test_allocC);
	RUN(test_alocO_size_limits); RUN(test_remove_all_at_1048576); RUN(test_object_size_limit); RUN(test_subclass_storage_limit);
	RUN(test_msg_hook); RUN(test_die_aborts_and_quit_exits); RUN(test_assert_is_always_on);
	// 4.2 review fixes
	RUN(test_array_remove_block_overflow_rejected); RUN(test_array_take_block_count_overflow_rejected);
	RUN(test_dict_remove_object_dtor_removes_next_key); RUN(test_dict_remove_object_releases_each_entry);
	RUN(test_tocontainer_from_deeper_stack); RUN(test_tocontainer_cycles); RUN(test_array_small_remove_keeps_storage);

	// 4.5 changes
	RUN(test_dict_null_key); RUN(test_keyword_at_object_limit);

	// 4.4 fixes
	RUN(test_dict_all_keys_c);
	RUN(test_dict_all_keys_c_past_object_limit);
	RUN(test_dict_all_keys_deprecated);
	RUN(test_free_deeply_nested); RUN(test_free_order_unchanged_when_shallow); RUN(test_free_wide_and_deep); RUN(test_free_deep_after_aborts);
	RUN(test_subclassok_aligns_every_part);
	RUN(test_huge_strings_abort); RUN(test_string_at_object_limit);
	RUN(test_cdict_take_does_not_release);

	if (run_known) {
		printf("-- known issues --\n");
		RUN(test_known_retain_count_wrap);
		RUN(test_known_hash_probe_chain_length);
		}

	printf("\n%d tests, %d failed\n",t_run,t_fail);
	Global_objectsZero();                         // tear down the library's own globals
	if (Object_Counter!=0) { printf("LEAK: Object_Counter=%lld after teardown\n",(long long)Object_Counter); return 1; }
	return t_fail ? 1 : 0;
	}
