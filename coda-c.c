/* www.coda-c.com  coda-c.c

Copyright (C) 2026 Stephen M. Jones

This file is part of Coda-C.

Coda-C is free software: you can redistribute it and/or modify it
under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at
your option) any later version.

Coda-C is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with Coda-C. If not, see <https://www.gnu.org/licenses/>.

*/

	#define _GNU_SOURCE 1

	#include <stdatomic.h>
	#include <stdarg.h>
	#include <math.h>
	#include <time.h>
	#include <sys/stat.h>
	#include <limits.h>
	#include <errno.h>

	#include <assert.h>
	#include <stdio.h>
	static_assert(EOF==(-1),"EOF has a bad value.");

	#define QWebsite "www.coda-c.com"
	#define QCopyYears	"2026"
	#define QVersion	"4.5"

	#define CODA_C_RAW  1
	#include "./coda-c.h"
	static inline void coda_lockit(void) { if (Coda_C_Locker) Coda_C_Locker(1); }
	static inline void coda_unlock(void) { if (Coda_C_Locker) Coda_C_Locker(0); }
bool CArray_insertAt(CArray self,int index,Obj obj);
void Array_dtor(Array self);
void Array_itor(Array self);
Char Char_FromString(Char self,char *str);
extern CDictionary Class_dictionary_dict;
void CMux_dtor(pointer cmux);
void *CMux_Data4Key(pointer cmux,char *key);
void *CMux_KeyData(pointer cmux,char *key,pointer data);
struct csKeyword_ *csKeyword_new(const char *key,pointer data);
void Dictionary_dtor(Dictionary self);
void Dictionary_hash_build(Dictionary dict);
bool DictHash_keyobj(Dictionary dict,char *key,pointer obj);
bool DictHash_keydel(Dictionary dict,char *key);
Obj DictHash_obj4key(Dictionary dict,char *key);
extern CArray Global_objectPointers;
void Global_objectAddress_unlocked(pointer address);
Obj Memory_aloc(int size,CodaCLASS *clas,int extra);
void Memory_keep2(Obj obj);
Obj Memory_newOO(CodaCLASS *clas,int count);
struct CodaStructMeta_ *Memory_metanext(struct CodaStructMeta_ *meta);
Char Root_Info(Root self);
extern CDictionary Signature_dictionary_dict;
int4 strlen_maxOdie(const char *string,const char *funstr,int extra);
extern CDictionary Version_dictionary_dict;

void clean_C(const void *vp) { freeC(*(void **)vp); }

$RETNONZERO pointer allocC(size_t size) {
	pointer address=calloc(1,size);
	if (!address) Die_Object(Os("allocC; out of memory!"),1);
	return(address);
	}

void freeC(pointer address) {
	free(address);
	}

$DEPRECATED pointer alocC(int4 size) {
	pointer address=calloc(1,size);
	if (!address) Die_Object(Os("alocC; out of memory!"),1);
	return(address);
	}

static double Array_FACTOR=1.60;

#define class CArray

	struct Array_ { Char name; Pointer alla; int count,nel,zerox; } ;

	#define eleAddr(ptr,index) (ptr->alla + ptr->zerox + (index))

	CodaClassZeros(etor,bits,kize,ekeep);
	#define CArray_dtor Array_dtor
	#define CArray_itor Array_itor
CodaClass(CArray,struct Array_,Root);

method$(Char,Info) {
	char *name=Array_name(self);
	if (!name) name="Dynamic pointer array";
	return Char_F("%s[%d] <%s>",kindO(self),Array_count(self),name);
	}

static int count2nel(int count) {
	if (count<32) count=32;
	int nel=(int)llround(count*Array_FACTOR); Assert_(nel>count+3);
	return(nel);
	}

static bool CArray_copyBlock(CArray self,int dix,int count,Pointer block) {
	Pointer pdest=eleAddr(self,dix);
	for(int j=0;j<count;++j) *pdest++ = *block++;
	return(1);
	}

static void CArray_copyBlockFromEnd(CArray self,int dix,int count,Pointer block) {
	Pointer pdest=eleAddr(self,dix+count); block+=count;
	for(int j=0;j<count;++j) *(--pdest) = *(--block);
	}

	static void CArray_initCap(CArray self,int capacity) ;
static CArray CArray_NewCap(int capacity) {
	CArray self=newO(CArray); freeC(_ alla);
		CArray_initCap(self,capacity);
	return(self);
	}

	static void CArray_Upgrade(CArray dest,int dix,int count,Pointer block,char *msg) ;
static void CArray_Smaller(CArray dest) {
	if (dest->nel<=count2nel(0)) return;
	int tenth=dest->nel/10;
	if (dest->count>tenth) return;
	CArray_Upgrade(dest,0,0,NULL,"Downsize");
	}

bool Array_removeBlock(Array self,int dix,int count) {
	if (count<0 || dix<0 || dix>_ count || count>_ count-dix) return(0);
	if (count==0) return(1);

	Pointer vec=eleAddr(self,dix);
	Obj single=0; Pointer delayed=0;
	if (count==1) single=vec[0];
	ei (classO(self)->etor) {
		size_t size=count*sizeof(pointer); delayed=allocC(size); cs_blockCopy(delayed,vec,size); }

	if (dix==0)				_ zerox+=count;
	ei (dix+count==_ count)	;
	else CArray_copyBlock(self,dix,_ count-dix-count,eleAddr(self,dix+count));
	_ count-=count;
	CArray_Smaller(self);

	if (count==1) etor_container(single,self);
	ei (delayed) {
		for(int j=count-1;j>=0;--j) etor_container(delayed[j],self);
		freeC(delayed);
		}
	return(1);
	}

static void CArray_Upgrade(CArray dest,int dix,int count,Pointer block,$UNUSED char *msg) {
	double want=((double)dest->count+count)*Array_FACTOR;
	if (want>=INT_MAX || want>=(double)SIZE_MAX/sizeof(pointer))
		Die_("array too large: %d + %d elements",dest->count,count);

	int capa=(int)llround(want);

	cleanO CArray grade=CArray_NewCap(capa); Assert_(grade->nel>dest->count+count);
		grade->count=dest->count+count;
		grade->zerox=(grade->nel - grade->count)/3; Assert_(grade->zerox>=1);
	CArray_copyBlock(grade,        0,dix,eleAddr(dest,0));
	CArray_copyBlock(grade,      dix,count,block);
	CArray_copyBlock(grade,dix+count,dest->count-dix,eleAddr(dest,dix));
	Char destName=dest->name;
	struct Array_ temp=(*dest); (*dest)=(*grade); (*grade)=temp;
	dest->name=destName; grade->name=0;
	}

bool Array_takeBlock(Array self,int index,int count,pointer block) {
	if (count<1) return(0);
	if (!(index>=0 && index<=_ count)) return(0);
	if (count>INT_MAX-_ count) return(0);
	Char msg=0; int tailcount=_ count - index;
	if (index==0) { msg="Expand Front";
		if (count<= _ zerox) {
			_ zerox-=count; _ count+=count;
			return CArray_copyBlock(self,index,count,block);
			}
		}
	ei (index==_ count) { msg="Expand End";
		if (_ nel - _ zerox - _ count >= count) {
			_ count+=count;
			return CArray_copyBlock(self,index,count,block);
			}
		}
	ei (index<tailcount) { msg="Insert Front";
		if (count<=_ zerox)	{
			_ zerox-=count; _ count+=count;
			       CArray_copyBlock(self,0,index,eleAddr(self,count));
			return CArray_copyBlock(self,index,count,block);
			}
		}
	else { msg="Insert End";
		if (_ nel - _ zerox - _ count >= count) {
			_ count+=count;
			CArray_copyBlockFromEnd(self,index+count,tailcount,eleAddr(self,index));
			return CArray_copyBlock(self,index,count,block);
			}
	  	}
	CArray_Upgrade(self,index,count,block,msg);
	return(1);
	}

bool CArray_insertAt(CArray self,int index,Obj obj) {
	return Array_takeBlock(self,index,1,&obj);
	}

method$(Char,ToString) { return Char_F("%s[%d]",kindO(self),_ count); }

#undef class

#define class Array

void $(dtor) {

	Pointer alla=_ alla,vec=eleAddr(self,0); int n=_ count;
	CArray_initCap(self,0);
	for(int j=n-1;j>=0;--j) etor_container(vec[j],self);
	freeC(alla);
	Array_removeAll(self);
	freeC(_ alla); _ alla=0;

	freeO(_ name); _ name=0;
	}

static void CArray_initCap(CArray self,int capacity) {
	_ count=0;
	_ nel=count2nel(_ count);
	if (capacity && _ nel<capacity) _ nel=capacity;
	_ zerox=(_ nel - _ count)/3; Assert_(_ zerox>=1);
	_ alla=allocC(_ nel*sizeof(pointer));
	}

void $(itor) { CArray_initCap(self,0); }

int $(get_count) {
	if (!self) return(0);
	return(_ count);
	}

Obj $(subInt,int ix) {
	if (ix<0 || ix>=_ count) return(0);
	return(*eleAddr(self,ix));
	}

$FROZEN_ARRAY pointer $(rawAddress) {
	return( (pointer)eleAddr(self,0) );
	}

#undef class
	typedef void OSig$(addObject,Obj obj) ;
	typedef Obj  OSig$(subInt,int ix) ;
	typedef int  OSig$(removeObject,Obj obj) ;
	typedef bool OSig$(removeLast) ;
	typedef void OSig$(removeAll) ;
	typedef Char OSig$(ToDelimiter,int index) ;
	typedef Char OSig$(ToStringSub,int index) ;
	typedef Obj  OSig$(NewBlock,int count,pointer data) ;

#define class Array

	CodaClassZeros(bits,kize);
	#define Array_etor  freeO
	#define Array_ekeep Memory_keep2
CodaClass(Array,struct Array_,Root);

method$(Char,Info) {
	char *name=_$(get_name);
	if (!name) name="Dynamic object array";
	return Char_F("%s[%d] <%s>",kindO(self),_$(get_count),name);
	}

Array Array_NewBlock(Array proto,int count,pointer block) {
	Array self=Memory_newO(proto?proto:Class_Array,1);
	_$(insertBlock,0,count,block);
	return(self);
	}

bool $(insertBlock,int index,int count,pointer block) {
	Pointer source=block;
	bool ret=Array_takeBlock(self,index,count,block);
	if (ret) for(int j=0;j<count;++j) ekeep_container(source[j],self);
	return(ret);
	}

bool $(insertAt,int index,Obj obj) {
	bool ret=CArray_insertAt(self,index,obj);
	if (ret) ekeep_container(obj,self);
	return(ret);
	}

bool $(removeAt,int dix) {
	return Array_removeBlock(self,dix,1);
	}

void $(addObject,Obj obj) {
	int4 nel=_$(get_count);
	_$(insertAt,nel,obj);
	}

bool $(takeObject,Obj $CONSUMED obj) {
	return CArray_insertAt(self,_$(get_count),obj);
	}

bool $(removeLast) {
	int4 nel=_$(get_count);
	return _$(removeAt,nel-1);
	}

bool $(replaceAt,int ix,Obj obj) {
	if (!(ix>=0 && ix<Array_count(self))) return(0);
	Pointer ptr=Array_rawAddress(self);
		ekeep_container(obj,self);
		Obj old=ptr[ix];
		ptr[ix]=obj;
		etor_container(old,self);
	return(1);
	}

method$(Char,xmlTag) { return Os("array"); (void)self; }

int $(removeObject,Obj object) {
	int removed=0;
	for(int j=0;j<Array_count(self);++j) {
		if (Array_sub(self,j)==object) {
			Array_removeAt(self,j);
			--j; ++removed;
			}
		}
	return(removed);
	}

void $(removeAll) {
	Array_removeBlock(self,0,Array_count(self));
	}

method$(Char,ToDelimiter,int index) {
	if (index==1 && Array_name(self)) return Char_F("<%s>(",Array_name(self));
	static Char da[]={ Os(", "), Os("("), Os(")"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) { return ToContainer( Array_sub(self,index) ); }

void $(set_name,char* name) {
	setO_take(_ name,(name && *name ? Char_Value(name) : 0));
	}

Char $(get_name) { return(_ name); }

$boot(StephenMJones) {
	CodaSig(get_count); CodaSig(subInt);
	CodaSig(NewBlock);
		CodaSig(addObject); CodaSig(removeLast);
		CodaSig(removeObject); CodaSig(removeAll);
	CodaSig(set_name); CodaSig(get_name);
	}

ConstChar Os_Set=Os("<set>");

void $(toaSet) { _$(set_name,0); _ name = Os_Set; }

bool $(isaSet) { return(_ name == Os_Set); }

#undef class

Char Array_Join(Array array,char *delimiter) {
	if (!array) return(0);
 	if (!delimiter) delimiter="";
	int4 j,nel=Array_count(array),nout=0;
	huge total=0,dsize=(huge)strlen(delimiter);
 	for(j=0;j<nel;++j) {
 		Obj obj=Array_sub(array,j);
  		if (isa_(obj,Char)) { ++nout; total+=(huge)strlen(obj); }
 		}
 	if (nout<1)	return Os("");
	huge need=total+dsize*(nout-1)+1;
	if (need>Memory_alocO_max()) return(0);
	Char blob=newOC(Char,(int)need);
	char *at=blob; nout=0; huge check=0;
 	for(j=0;j<nel;++j) {
 		Obj obj=Array_sub(array,j);
   		if (isa_(obj,Char)) {
			if (nout) { memcpy(at,delimiter,dsize); at+=dsize; check+=dsize; }
			size_t size=strlen(obj); memcpy(at,obj,size); at+=size; check+=size;
 			++nout;
 			}
 		}
	*at=0; ++check;
	Assert_(check == need);
 	return(blob);
 	}

typedef Char OSig(ToString)(Obj obj);               sig_(ToString);
typedef Obj  OSig(FromString)(Obj proto,char *str); sig_(FromString);

#define class Char
CodaClassZerosC();
CodaClass(Char,char,Root);

class Char_Value(const char *string) {
	if (!string) return(0);
	int4 len=strlen_maxOdie(string,__func__,0);
	Char self=newOC(Char,len+1); cs_blockCopy(self,string,len); return(self);
	}

class $FORMAT12 Char_F(char *cs,...) {
	char buf[4096]; va_list ap; va_start(ap,cs); vsnprintf(buf,sizeof(buf),cs,ap); va_end(ap);
	return Char_Value(buf);
	}

method$(Char,Info) {
	char b[48]; snprintf(b,40,"%s",self); b[40]=0;
	return Char_F("%s[%d]=\"%s\" aka char*",kindO(self),obj_(get_count,self),b);
	}

Char $(FromString,char *str) { return Char_Value(str); (void)self; }

method$(Char,ToString) { return(keepO(self)); }

method$(Char,xmlTag) { return Os("string"); (void)self; }

class $(NewBlock,int count,pointer address) {
	if (count<=0) return(0);
	class cp=newOC(class,count); memcpy(cp,address,count); return(cp);
	(void)self; }

$boot(StephenMJones) { CodaSig(FromString); CodaSig(NewBlock); }
#undef class

#define class ConstChar
CodaClassTransC(); CodaClass(ConstChar,char,Char);
#undef class

CDictionary Class_dictionary_dict=0;

CDictionary Class_dictionary_unlocked(void) {
	if (!Class_dictionary_dict) {
		Class_dictionary_dict=newO(CDictionary);
		Dictionary_set_name(Class_dictionary_dict,"The*Class*Dictionary");
		Global_objectAddress_unlocked(&Class_dictionary_dict);
		}
	return(Class_dictionary_dict);
	}

void Class_register(Obj obj) {
	coda_lockit();
	Dict_set(Class_dictionary_unlocked(),classO(obj)->kClass,obj);
	coda_unlock();
	}

void (*Coda_C_Locker)(bool lockit)=0;

	typedef struct keydata_ { char *key; pointer data; } keydata;

	typedef struct CMux_ {
		keydata *array;
		int4 nel,mask,count,empty;
		int4 pow,rebuilding,maxHop,flags;
		uint32_t (*hasher)(const char *key);
		char resv[64-sizeof(pointer)-8*sizeof(int4)-sizeof(pointer)];
		} *CMux;

 static_assert(CodaCOSize==sizeof(struct CMux_),"TOTAL SIZE must equal 64");

	#define CMUXMINPOW  4
	#define CMUXMAXPOW 28

 void CMux_itor2(CMux mux,int pow) {
	mux->pow=pow;
	mux->nel=(1<<pow);
	mux->mask=(mux->nel -1);
	mux->array=allocC(sizeof(keydata)*mux->nel);
	mux->empty=0;
	mux->maxHop=0;
	}

static void CMux_itor(CMux mux) {
	CMux_itor2(mux,CMUXMINPOW);
	}

void CMux_dtor(pointer cmux) {
	CMux mux=cmux;
	freeC(mux->array); mux->array=0;
	}

void *CMux_Data4Key(pointer cmux,char *key) {
	CMux mux=cmux; if (!mux->array) return(0);
	uint32_t h=(uint32_t)(uintptr_t)key;
	for(int j=0;j<mux->nel;++j) {
		int ix=(int)((h+(uint32_t)j)&(uint32_t)mux->mask);
		keydata *ele=(&mux->array[ix]);
		char *cp=ele->key; if (!cp) break;
		if (cp==key) return ele->data;
		}
	return(0);
	}

static void CMux_Rebuild(CMux mux,int count) {
	Assert_(!mux->rebuilding);
	int pow=0;
	for(pow=CMUXMINPOW;pow<CMUXMAXPOW;++pow)  {
		int nel=(1<<pow);
		if (nel>=count) break;
		}
	CMux grade=alocO(sizeof(struct CMux_)); CMux_itor2(grade,pow);
		grade->rebuilding=1;
		for(int j=0;j<mux->nel;++j) {
			keydata *ele=(&mux->array[j]);
			if (ele->data) CMux_KeyData(grade,ele->key,ele->data);
			}
		grade->rebuilding=0;

		struct CMux_ temp;
		temp=(*mux); (*mux)=(*grade); (*grade)=temp;
	CMux_dtor(grade); freeO(grade);
	}

static void CMux_Check(CMux mux) {
	int eigth=mux->nel/8;
	if (mux->nel - mux->count - mux->empty < eigth) {
		CMux_Rebuild(mux,mux->count*2);
		}
	}

void *CMux_KeyData(pointer cmux,char *key,pointer data) {
	CMux mux=cmux; if (!mux->array) CMux_itor(mux);
	uint32_t h=(uint32_t)(uintptr_t)key;
	for(int j=0;j<mux->nel;++j) {
		int ix=(int)((h+(uint32_t)j)&(uint32_t)mux->mask);
		keydata *ele=(&mux->array[ix]);
		if (!ele->key || ele->key==key) {
			if (!data && !ele->data) return(0);
			ei (!ele->key) ++mux->count;
			ei (!data &&  ele->data) { --mux->count; ++mux->empty; }
			ei ( data && !ele->data) { ++mux->count; --mux->empty; }
			ele->key=key;
			ele->data=data;
			if (j>mux->maxHop) mux->maxHop=j;
			CMux_Check(mux);
			return(0);
			}
		}
	Die_("CMux; hash full, dynamic expansion failed.");
	return(data);
	}

	typedef struct csKeyword_ {
		struct csKeyword_ *nxt;
		pointer data;
		char key[];
		} csKeyword;

	struct Dictionary_ {
		csKeyword *list;
		Char name;
		struct CMux_ mux;
		};

Char CMux_Diag(pointer cmux,char *name) {
	CMux mux=cmux;
	if (!name) name="CMux";
	return Char_F(
		"%s[%d], nel %d, empty %d, maxHop %d, pow %d, RB %d, flags %d, mask 0x%x, array %p, hasher %p",
		name,
		mux->count, mux->nel, mux->empty, mux->maxHop,
		mux->pow, mux->rebuilding, mux->flags, mux->mask,
		mux->array, mux->hasher);
	}

Char Dictionary_Diag(Dictionary dict) {
	char *name=Dictionary_name(dict);
	if (!name) name=kindO(dict);
	CMux mux=(&dict->mux);
	return CMux_Diag(mux,name);
	}

Char Array_Diag(Array array) {
	return Char_F("%s[%d], nel %d, zeroIndex %d",kindO(array),array->count,array->nel,array->zerox);
	}

$boot() {
	Version_register( "Coda-C",
	Os(QVersion ", " QWebsite ", Copyright (c) " QCopyYears "  Stephen M. Jones, Affero GPL 3."
	"\000"));
	static_assert(sizeof(huge)==8,"wrong size huge?");
	static_assert(sizeof(int)==4,"int must be 32-bit");
	}

	typedef struct CodaStructMeta_ {
		CodaCLASS *clas;
		unsigned int size:24;
		unsigned int fsegs:8;
		_Atomic unsigned short count;
		unsigned short metasize;
		} CodaStructMeta;

	#define meta2obj(meta)	( (void *)(&meta[1]))
	#define obj2meta(obj)	( &((CodaStructMeta *)obj)[-1] )
	#define obj2meta0(obj)  ( (CodaStructMeta *)( ((void *)obj) - obj2meta(obj)->metasize ) )

	enum { CodaMaxMeta=99 };
	enum { CodaMaxSize=0xFFFFFF, CodaMaxMetaSize=0xFFFF, CodaMaxCount=0xFFFF };

bool OisaClass(Obj obj,Obj classobj) {
	CodaCLASS *hunt=classO(classobj);
	CodaCLASS *clas=classO(obj);
	for(int j=0;j<=CodaMaxMeta;++j) {
		if (clas==hunt) return(1);
		clas=clas->superClass; if (!clas) break;
		}
	return(0);
	}

static inline DTOR2 dtor2_from1(DTOR1 fun) { return (DTOR2)(uintptr_t)fun ; }

void etor_container(Obj obj,Obj self) {
	CodaStructMeta *meta=obj2meta(self);
	CodaCLASS *clas=meta->clas;
	if (!clas->etor) return;
	if (clas->bits!=bits_Etor2) clas->etor(obj);
	  else dtor2_from1(clas->etor)(obj,self);
	}

void ekeep_container(Obj obj,Obj self) {
	CodaStructMeta *meta=obj2meta(self);
	CodaCLASS *clas=meta->clas;
	if (!clas->ekeep) return;
	if (clas->bits!=bits_Etor2) clas->ekeep(obj);
	  else dtor2_from1(clas->ekeep)(obj,self);
	}

typedef void OSig$(setKey,char *key,Obj obj) ;
typedef Obj  OSig$(subKey,char *key) ;
typedef bool OSig$(removeKey,char *key) ;
typedef Char OSig$(xmlTag) ;

#define class Dictionary

void $(dtor) {

	csKeyword *ptr=_ list,*nxt=0; _ list=0; _ mux.count=0;
	if (_ mux.hasher) { CMux_dtor(& _ mux); _ mux.hasher=0; }
	for(;ptr;ptr=nxt) {

		nxt=ptr->nxt;
		etor_container(ptr->data,self);
		freeC(ptr);
		}
	freeO(_ name); _ name=0; _ list=0; _ mux.count=0;
	}

	CodaClassZeros(itor,bits,kize);
	#define Dictionary_etor  freeO
	#define Dictionary_ekeep Memory_keep2
CodaClass(Dictionary,struct Dictionary_,Root);

int $(get_count) {
	if (!self) return(0);
	return(_ mux.count);
	}

void $(setKey,char *key,Obj obj) {
	if (_ mux.hasher) { DictHash_keyobj(self,key,obj); return; }
	if (!obj) { _$(removeKey,key); return; }
	ekeep_container(obj,self);
	csKeyword *ptr;
	for(ptr=_ list;ptr;ptr=ptr->nxt) { if (cs_exact(key,ptr->key)) break; }
	if (ptr) {
		Obj old=ptr->data;
		ptr->data=obj;
		etor_container(old,self);
		}
	  else {
		++_ mux.count;
		ptr=csKeyword_new(key,obj);
		ptr->nxt=_ list; _ list=ptr;
		}
	_$(auto);
	}

bool $(removeKey,char *key) {
	if (_ mux.hasher) return DictHash_keydel(self,key);
	csKeyword *ptr,*pre;
	for(pre=0,ptr=_ list;ptr;pre=ptr,ptr=ptr->nxt) { if (cs_exact(key,ptr->key)) break; }
	if (ptr) {
		if (!pre) _ list=ptr->nxt;
		  else	  pre->nxt=ptr->nxt;
		--_ mux.count;
		etor_container(ptr->data,self);
		freeC(ptr);
		return(1);
		}
	return(0);
	}

int $(removeObject,Obj obj) {
	int removed=0;
	for(csKeyword *pre=0,*nxt=0,*ptr=_ list;ptr;ptr=nxt) {
 		nxt=ptr->nxt;
		if (ptr->data!=obj) { pre=ptr; continue; }
		++removed;
		if (_ mux.hasher) {
			ptr->data=0;
			if (!DictHash_keydel(self,ptr->key)) Die_("Internal error, hash delete failed!");
			}
		  else {
			if (!pre) _ list=nxt;
			  else	  pre->nxt=nxt;
			--_ mux.count;
			freeC(ptr);
 			}
 		}
	for(int j=0;j<removed;++j) etor_container(obj,self);
 	return(removed);
 	}

Obj $(subKey,char *key) {
	if (!key) return(0);
	if (_ mux.hasher) return DictHash_obj4key(self,key);
	for(csKeyword *ptr=_ list;ptr;ptr=ptr->nxt) if (cs_exact(key,ptr->key)) return(ptr->data);
	return(0);
	}

$DEPRECATED $FROZEN_DICT Pointer $(AllKeys) {
	int nel=Dictionary_count(self); if (nel<=0) return(0);
	Pointer vec=newOC(Pointer,nel);
	csKeyword *ptr=_ list;
	for(int j=0;ptr;ptr=ptr->nxt,++j)
		vec[(nel-1-j)]=ptr->key;
	return(vec);
	}

method$(Char,Info) {
	int nel=Dictionary_count(self);
	char *name=Dictionary_name(self);
	if (!name) name="Keyword array";
	return Char_F("%s[%d] <%s>",kindO(self),nel,name);
	}

method$(Char,xmlTag) { return Os("dict"); (void)self; }

method$(Char,ToDelimiter,int index) {
	if (index==1 && Dictionary_name(self)) return Char_F("<%s>{",Dictionary_name(self));
	static Char da[]={ Os(", "), Os("{"), Os("}"), Os("?") }; return da[index&3];
	}

method$(Char,ToStringSub,int index) {
	Keyword key=Dictionary_keywordSub(self,index);
	cleanO Array temp=newO(Array);
	Array_takeObject(temp,Char_Value(key->word));
	Array_takeObject(temp,ToContainer(key->item));
	Char blob=Array_Join(temp," : ");
	return(blob ? blob : Os("?Dict-ToStringSub-Overflow?") );
	}

void $(set_name,char* name) {
	setO_take(_ name,(name && *name ? Char_Value(name) : 0));
	}

Char $(get_name) { return _ name; }

$boot(StephenMJones) {
	CodaSig(get_count);
	CodaSig(set_name); CodaSig(get_name);
	CodaSig(setKey); CodaSig(subKey);
	CodaSig(removeKey); CodaSig(removeObject);
	}

void $(takeKey,char *key,Obj $CONSUMED obj) {
	Dict_set(self,key,obj);
	etor_container(obj,self);
	}

#undef class

#define class CDictionary
	CodaClassZeros(etor,itor,bits,kize,ekeep);
	#define CDictionary_dtor    Dictionary_dtor
CodaClass(CDictionary,struct Dictionary_,Root);

method$(Char,Info) {
	int nel=Dictionary_get_count(self);
	char *name=Dictionary_get_name(self);
	if (!name) name="C Keyword array of raw pointers";
	return Char_F("%s[%d] <%s>",kindO(self),nel,name);
	}

method$(Char,ToString) { return Char_F("%s[%d]",kindO(self),Dictionary_get_count(self)); }

#undef class

	#define THRESHOLD 32

void Dictionary_auto(Dictionary dict) {
	if (dict->mux.hasher) return;
	if (dict->mux.flags) return;
	if (dict->mux.count >= THRESHOLD) {
		Dictionary_hash_default(dict);
		}
	}

int4 Dictionary_autoDisable(Dictionary dict,bool disable) {
	dict->mux.flags=disable;
	return(THRESHOLD);
	}

	static uint32_t hash_seed_val=0;

	static uint32_t hash_seed(void) {
		if (!hash_seed_val) {
			uint64_t seed=((uint64_t)time(0)<<32) ^ (uint64_t)clock() ^
						  ((uint64_t)(uintptr_t)&seed<<16) ^ (uintptr_t)&hash_seed;
			uint32_t mixed=(uint32_t)(seed ^ seed>>32);
			hash_seed_val=(mixed ? mixed : 1);
			}
		return(hash_seed_val);
		}

$boot(hash) { hash_seed(); }

static uint32_t hash_FNVmixSeed(const char *string) {
	const unsigned char *str=(const unsigned char *)string;
    uint32_t hash = 2166136261u, prime = (hash_seed() & ~7u) | 3;
	for(uint32_t cc;0!=(cc= *str++);) { hash ^= cc;   hash *= prime; }
	hash ^= hash >> 16; hash *= 0x85ebca6bu;
	hash ^= hash >> 13; hash *= 0xc2b2ae35u;
	hash ^= hash >> 16;
	return(hash);
	}

void Dictionary_hash_default(Dictionary dict) {
	return Dictionary_hash(dict,hash_FNVmixSeed);
	}

	void CMux_itor2(CMux ptr,int pow) ;

void Dictionary_hash(Dictionary dict,uint32_t (*hasher)(const char *string)) {
	if (dict->mux.hasher==hasher) return;
	CMux_dtor(&dict->mux);
	dict->mux.hasher=hasher;
	if (!hasher) return;
	Dictionary_hash_build(dict);
	}

	#define CMUXMINPOW2  4
	#define CMUXMAXPOW2 30
	#define CMUXMINNEL2 (1<<CMUXMINPOW2)

void Dictionary_hash_build(Dictionary dict) {
	CMux mux=(&dict->mux); Assert_(mux->hasher);
	int need=( mux->count*1.50 + .5 );
	int pow;
	for(pow=CMUXMINPOW2;pow<CMUXMAXPOW2;++pow) {
		int nel=(1<<pow);
		if (nel>=need) break;
		}
	CMux_itor2(mux,pow);
	int count=0;
	for(csKeyword *pre=0,*ptr=dict->list;ptr;pre=ptr,ptr=ptr->nxt) {
		++count;
		char *key=ptr->key;
		uint32_t hash=mux->hasher(key);
		int j;
		for(j=0;j<mux->nel;++j) {
			int ix= (hash+j)&mux->mask;
			keydata *ele=(&mux->array[ix]);
			if (!ele->key) {
				ele->key= ptr->key;
				ele->data= pre;
				if (j>mux->maxHop) mux->maxHop=j;
				break;
				}
			}
		if (j>=mux->nel) Die_("bug--out of room?");
		}
	dict->mux.count=count;
	}

static void DictHash_Check(Dictionary dict) {
	CMux mux=(&dict->mux);
	int eigth=mux->nel/4;
	if ((mux->nel - mux->count - mux->empty < eigth) ||
			(mux->nel>(CMUXMINNEL2) && mux->nel> 4*mux->count)) {
		CMux_dtor(&dict->mux);
		Dictionary_hash_build(dict);
		}
	}

	#define DELETED ((pointer)1)

	static int4 DictHash_keySlot(Dictionary dict,char *key) ;

bool DictHash_keyobj(Dictionary dict,char *key,pointer obj) {
	if (!obj) return DictHash_keydel(dict,key);
	CMux mux=(&dict->mux); Assert_(mux->array); Assert_(key); Assert_(mux->hasher);
	uint32_t hash=mux->hasher(key);
	ekeep_container(obj,dict);
	int freeslot=EOF;
	for(int j=0;j<mux->nel;++j) {
		int ix= (hash+j)&mux->mask;
		keydata *ele=(&mux->array[ix]);
		char *dict_key=ele->key;
		if (!dict_key) {
			if (freeslot!=EOF) { ele=(&mux->array[freeslot]); --mux->empty; }
			++dict->mux.count;
			csKeyword *ptr=csKeyword_new(key,obj);
			ptr->nxt=dict->list; dict->list=ptr;
			ele->key= ptr->key;
			ele->data= 0;
			if (ptr->nxt) {
				int nix=DictHash_keySlot(dict,ptr->nxt->key);
					Assert_(mux->array[nix].data==0);
				mux->array[nix].data=ptr;
				}
			if (j>mux->maxHop) mux->maxHop=j;
			DictHash_Check(dict);
			return(0);
			}
		ei (dict_key==DELETED) {
			if (freeslot==EOF) freeslot=ix;
			}
		ei (cs_exact(dict_key,key)) {
			csKeyword *ptr= (csKeyword*)(dict_key -offsetof(csKeyword,key));
			Obj oldobj=ptr->data;
			ptr->data=obj;
			etor_container(oldobj,dict);
			return(0);
			}
		}
	Die_("hash full, dynamic expansion failed. key(%s), obj %p",key,obj);
	}

bool DictHash_keydel(Dictionary dict,char *key) {
	CMux mux=(&dict->mux); Assert_(mux->array); Assert_(key); Assert_(mux->hasher);
	uint32_t hash=mux->hasher(key);
	for(int j=0;j<mux->nel;++j) {
		int ix= (hash+j)&mux->mask;
		keydata *ele=(&mux->array[ix]);
		char *dict_key=ele->key;
		if (!dict_key) return(0);
		ei (dict_key==DELETED) ;
		ei (cs_exact(dict_key,key)) {
			csKeyword *ptr= (csKeyword*)(dict_key -offsetof(csKeyword,key));
			Obj oldobj=ptr->data;
			csKeyword *pre=ele->data;
			if (!pre) dict->list=ptr->nxt;
			  else      pre->nxt=ptr->nxt;
			if (ptr->nxt) {
				int nix=DictHash_keySlot(dict,ptr->nxt->key);
					Assert_(mux->array[nix].data==ptr);
				mux->array[nix].data=pre;
				}
			freeC(ptr); --dict->mux.count;
			ele->key=DELETED; ++mux->empty;
			ele->data= 0;
			DictHash_Check(dict);
			etor_container(oldobj,dict);
			return(1);
			}
		}
	return(0);
	}

static int4 DictHash_keySlot(Dictionary dict,char *key) {
	CMux mux=(&dict->mux);
	uint32_t hash=mux->hasher(key);
	for(int j=0;j<mux->nel;++j) {
		int ix= (hash+j)&mux->mask;
		char *dictkey= mux->array[ix].key; if (!dictkey) break;
		if (dictkey==key) return(ix);
		}
	Die_("can't find valid key(%s)?",key);
	}

Obj DictHash_obj4key(Dictionary dict,char *key) {
	CMux mux=(&dict->mux); Assert_(mux->array);
	uint32_t hash=mux->hasher(key);
	for(int j=0;j<mux->nel;++j) {
		int ix= (hash+j)&mux->mask;
		keydata *ele=(&mux->array[ix]);
		char *dict_key=ele->key; if (!dict_key) break;
		if (dict_key!=DELETED && cs_exact(key,dict_key)) {
			csKeyword *ptr= (csKeyword*)(dict_key -offsetof(csKeyword,key));
			return(ptr->data);
			}
		}
	return(0);
	}

Keyword Dictionary_scan(Dictionary dict) {
	if (!dict) return(0);
	csKeyword *head=dict->list;
	if (!head) return(0);
	return((Keyword)&head->data);
	}

Keyword Dictionary_next(Keyword element) {
	Pointer dataptr=(Pointer)element;
	csKeyword *ptr=(csKeyword *)(&dataptr[-1]);
	if (!ptr->nxt) return(0);
	return((Keyword)&ptr->nxt->data);
	}

Keyword Dictionary_keywordSub(Dictionary dict,int index) {
	csKeyword *ptr; int j=0;
	for(ptr=dict->list;ptr;ptr=ptr->nxt,++j) if (index==j) break;
	if (!ptr) return(0);
	return((Keyword)&ptr->data);
	}

#if 1==0

Keyword Dictionary_keywordFromWord(char *word) {
	}

#endif

CArray Global_objectPointers=0;

void Global_objectAddress_unlocked(pointer address) {
	if (!Global_objectPointers) Global_objectPointers=newO(CArray);
	Array_addObject(Global_objectPointers,address);
	}

void Global_objectAddress(pointer address) {
	coda_lockit();
	Global_objectAddress_unlocked(address);
	coda_unlock();
	}

void Global_objectsZero(void) {
	if (!Global_objectPointers) return;
	int nel=Array_count(Global_objectPointers);
	Pointer vector=Array_rawAddress(Global_objectPointers);
	for(int j=nel-1;j>=0;--j) {
		Pointer address=vector[j];
		freeO(*address); *address=0;
		}
	freeO(Global_objectPointers); Global_objectPointers=0;
	}
#define class Keyword

static void $(dtor) { freeO(_ item); }

	CodaClassZeros(etor,itor,bits,ekeep);
	#define Keyword_kize    sizeof(struct Keyword_)
CodaClass(Keyword,struct Keyword_,Root);

class Keyword_Value(char *word,Obj item) {
	if (!word) return(0);
	int4 len=strlen_maxOdie(word,__func__,sizeof(Keyword));
	class self=newOC(class,len+1); cs_blockCopy(_ word,word,len);
	_ item=keepO(item);
	return(self);
	}

class Keyword_TakeItem(char *word,Obj item) {
	if (!word) return(0);
	int4 len=strlen_maxOdie(word,__func__,sizeof(Keyword));
	class self=newOC(class,len+1); cs_blockCopy(_ word,word,len);
	_ item=item;
	return(self);
	}

method$(Char,Info) {
	cleanO Char msg=obj_(Info,_ item);
	return Char_F("Keyword[%d+%d] {%s : %s}",classO(self)->kize,Root_count(self),_ word,msg);
	}

method$(Char,xmlTag) { return Os("keyword"); (void)self; }

method$(Char,ToString) {
	cleanO Char msg=ToContainer(_ item);
	return Char_F("<keyword>{%s : %s}",_ word,msg);
	}

void $(set_item,Obj object) { setO(_ item,object); }

Obj $(get_item) { return(_ item); }

#undef class

	#define alocOCE(sz,cl,ex)	Memory_aloc(sz,cl,ex)

	static_assert(CodaMetaSize==sizeof(CodaStructMeta),"MetaSize Error.");
	static_assert(sizeof(struct CodaPublicMeta_)==sizeof(CodaStructMeta),"MetaSize Error 2.");

huge Memory_alocO_max(void) { return CodaMaxSize; }

Obj Memory_alocO(int size) { return Memory_aloc(size,0,0); }

_Atomic huge Object_Counter=0;

Obj Memory_aloc(int size,CodaCLASS *clas,int extra) {
	if (size<0 || size>CodaMaxSize)
		Die_("object size %d range (0..%d) class: %s",size,(int)CodaMaxSize,(clas ? clas->kClass : "?ZERO?"));
	if (extra<0 || extra>(int)(CodaMaxMetaSize-CodaMetaSize))
		Die_("subclass storage %d too large (limit %d) class: %s",
			extra,(int)(CodaMaxMetaSize-CodaMetaSize),(clas ? clas->kClass : "?ZERO?"));
	CodaStructMeta *first=allocC(extra+CodaMetaSize+size);
	CodaStructMeta *meta=first; if (extra) meta= (CodaStructMeta *) ( ((char *)first) + extra);
	meta->metasize=extra+CodaMetaSize;
	meta->size=size;
	meta->count=1;
	meta->fsegs=0;
	meta->clas=clas;
	if (!clas) ++Isa_Void.instances;
	++Object_Counter;
	return(meta2obj(meta));
	}

	CodaStructMeta *Memory_metanext( CodaStructMeta *meta) ;
	int Memory_totalMeta0Size(CodaStructMeta *meta) ;

bool Memory_SecurityOn=1;

	static void *(* const volatile Memory_wipe)(void *,int,size_t)=memset;

	enum { FREE_STACK=64*1024 };
	static __thread CArray free_wait=0;
	static __thread char *free_top=0;

void Memory_free(Obj obj) {
	if (!obj) return;
	if (isOs(obj)) return;
	CodaStructMeta *meta=obj2meta0(obj);

#if _WIN32
	if (!meta->count || meta->count==CodaMaxCount) return;
	int count= --meta->count;
#else
	unsigned short seen=atomic_load_explicit(&meta->count,memory_order_relaxed);
	do { if (!seen || seen==CodaMaxCount) return; }
	while (!atomic_compare_exchange_weak_explicit(&meta->count,&seen,(unsigned short)(seen-1),
		memory_order_acq_rel,memory_order_relaxed));
	int count=seen-1;
#endif

	if (count==0) {

		char *here=__builtin_frame_address(0),*top=free_top;
		if (here>top) free_top=here;
		  else if (top-here>FREE_STACK) {
			if (!free_wait) free_wait=newO(CArray);
			Array_add(free_wait,meta);
			return;
			}
	destroy:;

		CodaStructMeta *ptr=meta;
		for(int j=0;ptr && j<CodaMaxMeta;ptr=Memory_metanext(ptr),++j) {
			CodaCLASS *clas=ptr->clas;
			if (!clas) --Isa_Void.instances;
			while (clas) {
				if (clas->dtor) clas->dtor(meta2obj(ptr));
				--clas->instances;
				if (clas->bits!=bits_Trans) break;
				clas=clas->superClass;
				}
			}
		Assert_(!ptr);
		if (Memory_SecurityOn) Memory_wipe(meta,0,Memory_totalMeta0Size(meta));
		freeC(meta);
		--Object_Counter;

		if (free_wait) {
			if (free_wait->count) meta=*eleAddr(free_wait,--free_wait->count);
			  else { meta=obj2meta0(free_wait); free_wait=0; }
			goto destroy;
			}
		free_top=top;

		}
	}

Obj Memory_keep(Obj obj) {
	if (!obj) return(obj);
	if (isOs(obj)) return(obj);
	CodaStructMeta *meta=obj2meta0(obj);
#if _WIN32
	if (meta->count && meta->count!=CodaMaxCount) ++meta->count;
#else
	unsigned short seen=atomic_load_explicit(&meta->count,memory_order_relaxed);
	do { if (!seen || seen==CodaMaxCount) return(obj); }
	while (!atomic_compare_exchange_weak_explicit(&meta->count,&seen,(unsigned short)(seen+1),
		memory_order_relaxed,memory_order_relaxed));
#endif
	return(obj);
	}

void Memory_keep2(Obj obj) { Memory_keep(obj); }

void Memory_clean(const void *vp) {
	Memory_free(*(Obj *)vp);
	}

CodaCLASS* Memory_class(Obj obj) {
	if (!obj) return(&Isa_Void);
	if (isOs(obj)) return(&Isa_ConstChar);
	CodaStructMeta *meta=obj2meta(obj);
	if (!meta->clas) return(&Isa_Void);
	return(meta->clas);
	}

int4 Memory_size(Obj obj) {
	if (!obj) return(0);
	if (isOs(obj)) return cs_length(obj)+1;
	return obj2meta(obj)->size;
	}

int4 Memory_count(Obj obj) {
	if (!obj) return(-1);
	if (isOs(obj)) return(0);
	return obj2meta0(obj)->count;
	}

huge Class_instanceCount(CodaCLASS *clas) {
	return clas ? clas->instances : Isa_Void.instances;
	}

static void Class_instanceChain(CodaCLASS *clas,int d) {
	if (!clas) { Isa_Void.instances+=d; return; }
	while (clas) {
		clas->instances+=d;
		if (clas->bits!=bits_Trans) break;
		clas=clas->superClass;
		}
	}

CodaCLASS* Memory_reclass(Obj obj,CodaCLASS *clas) {
	if (!obj || isOs(obj)) return(0);
	CodaStructMeta *meta=obj2meta(obj);
	CodaCLASS *oldc=meta->clas; meta->clas=clas;
	if (oldc!=clas) { Class_instanceChain(oldc,-1); Class_instanceChain(clas,+1); }
	return(oldc);
	}

	static int pow2align=0;
int Memory_align(int pow2) { int old=pow2align; pow2align=pow2; return(old); }

static pointer Memory_pack(void *enclosed,int newsize,void *clas) {
	Assert_(enclosed && newsize>0); Assert_(pow2align==0 || newsize%pow2align==0);
	CodaStructMeta* eeta=obj2meta(enclosed);
	int avail= eeta->metasize - 2*CodaMetaSize;
	if (newsize>avail) Die_("Internal Error: newsize %d, avail %d",newsize,avail);
	CodaStructMeta* meta= (CodaStructMeta*)( ((char *)eeta) - newsize - CodaMetaSize);

	meta->metasize= eeta->metasize - newsize - CodaMetaSize;
	meta->size=newsize;
	meta->count=1;
	meta->fsegs= eeta->fsegs+1;
	meta->clas=clas;
	return(meta2obj(meta));
	}

 static Obj Memory_newOOR(CodaCLASS *clas,int count,int extra) {
	if (!clas) Die_(">>>use alocO() instead of newO() to make VOID class objects!");
	Assert_(extra>=0);
	Assert_(count>=0);
	if (count==0 && clas->bits!=bits_Zerok)
		Die_("You can't use count==0 for this class(%s). see: bits_Zerok",clas->kClass);
	Assert_(clas->superNel>=1); Assert_(clas->size>0);
	huge big=(huge)count*clas->size;
	if (clas->kize) big=(huge)clas->kize+count;
	if (big+extra>CodaMaxSize)
		Die_("%s: %d x %d bytes is too large for one object",clas->kClass,count,(int)clas->size);
	int size=(int)big,trans=0;

	int supNel=clas->superNel;
	if (clas->bits==bits_Trans) {
		size=0; trans=1;
		if (supNel!=1 && count!=1)
			Die_("You can't create multiple of Arrayed Classes(%d * %d)",supNel,count);
		supNel*=count;
		}
	Obj obj=0;
	if (clas->superClass && clas->superClass->bits!=bits_Root) {
		if (count!=1 && !trans)	{
			Die_("You can only ARRAY Bases classes(super==Root) OR Transparent classes! { %s }",clas->kClass);
			}
		obj=Memory_newOOR(clas->superClass,supNel,extra+size+(size?CodaMetaSize:0));
		if (size)	obj=Memory_pack(obj,size,clas);
		  else		obj2meta(obj)->clas=clas;
		}
	  else	{
		obj=alocOCE(size,clas,extra);
		}
	++clas->instances;
	if (clas->itor) clas->itor(obj);
	return(obj);
	}

Obj Memory_newOO(CodaCLASS *clas,int count) { return Memory_newOOR(clas,count,0); }

Obj Memory_newO(Obj obj,int nel) {
	return Memory_newOO(Memory_class(obj),nel);
	}

struct CodaStructMeta_ *Memory_metanext( struct CodaStructMeta_ *meta) {
	if (meta->fsegs<=0) return(0);
	return ((void*)meta)+meta->size+CodaMetaSize;
	}

	int Memory_totalMeta0Size(CodaStructMeta *meta) {
		int j=0,total=0;
		for(j=0;meta && j<CodaMaxMeta;meta=Memory_metanext(meta),++j) { total+=meta->size+CodaMetaSize; }
		Assert_(j<CodaMaxMeta);
		return(total);
		}

CodaCLASS* baseClass(CodaCLASS* clas) {
	if (clas) while(clas->bits==bits_Trans) {
		clas=clas->superClass;
		if (!clas) break;
		}
	return(clas);
	}

Obj Memory_objectToClass(Obj obj,CodaCLASS* newClass) {
	if (!obj || !newClass)	return(obj);
	if (isOs(obj)) return(obj);
	CodaCLASS *clas=Memory_class(obj);
	if (!clas)				return(obj);
	if (clas==newClass)		return(obj);

	CodaCLASS *base=baseClass(newClass);
	CodaStructMeta *meta=obj2meta0(obj);
	for(CodaStructMeta *ptr=meta;ptr;ptr=Memory_metanext(ptr)) {
		if (baseClass(ptr->clas)==base) return meta2obj(ptr);
		}
	return(0);
	}

Obj Memory_superObject(Obj obj) {
	if (obj) {
		if (isOs(obj)) return(0);
		CodaStructMeta *meta=obj2meta(obj);
		meta=Memory_metanext(meta); if (!meta) return(0);
		return meta2obj(meta);
		}
	return(obj);
	}

void (*Msg_hook)(Char msg,int log)=0;

void Msg_Object(Char $CONSUMED msg,int log) {
	if (Msg_hook) Msg_hook(msg,log);
	  else	fprintf(stderr,"%s\n",msg);
	freeO(msg);
	}

void (*Die_hook)(Char msg,int trace)=0;

Obj $NORETURN Die_Object(Char $CONSUMED msg,int trace) {
	if (Die_hook) Die_hook(msg,trace);
	  else	fprintf(stderr,"%s\n",msg);
	freeO(msg);
	if (!trace) exit(-1);
	abort();
	exit(-2);
	}

#define class Pointer
CodaClassZerosC();
CodaClass(Pointer,pointer,Root);

class Pointer_Value(pointer value) {
	class self=newO(class); *self=value; return(self);
	}

class $(NewBlock,int count,pointer block) {
	if (count<=0) return(0);
	class source=block; self=newOC(class,count);
	for(int j=0;j<count;++j) self[j]=source[j];
	return(self);
	} $boot1(NewBlock);

method$(Char,Info) { return Char_F("Pointer[%d] aka void**",Pointer_count(self)); }

method$(Char,ToDelimiter,int index) {
	static Char da[]={ Os(", "), Os("<pointer>["), Os("]"), Os("?") }; return da[index&3];
	(void)self; }

method$(Char,ToStringSub,int index) { return Char_F("%p",self[index]); }

method$(Char,ToString) { return Char_F("%p",*self); }

#undef class

int Pointer_length(pointer address) {
	Pointer self=address; if (!self) return(0);
	int nel=0; for(;self[nel];++nel) ;
	return(nel);
	}

typedef int   OSig(get_count)(Obj obj) ;           sig_(get_count);
typedef Char  OSig(Info)(Obj obj) ;                sig_(Info);
typedef void  OSig(set_name)(Obj obj,char* name) ; sig_(set_name);
typedef Char  OSig(get_name)(Obj obj) ;            sig_(get_name);

#define class Root

CodaClassZeros(dtor,etor,itor,kize,ekeep); CodaClass_Root();
Coda_Class(Root,void,0);

Char (*Root_Diag)(Obj self)=0;

Char $(Info) {
	char *class=kindO(self);
	int nel=sizeO(self);
	cleanO Char msg=(Root_Diag?Root_Diag(self):Os(""));
	char* sep=(Root_Diag?"\n":"");
	int count=Root_count(self);
	int kize=classO(self)->kize;
	if (kize)	return Char_F("Class:%s[%d+%d][size=%d]%s%s",class,kize,count,nel,sep,msg);
	  			return Char_F("Class:%s[%d][size=%d]%s%s",   class,     count,nel,sep,msg);
	} $boot1(Info);

method$(Char,get_name) { return(0); (void)self; }

int $(get_count) {
	CodaCLASS* clas=classO(self);
	if (clas->kize) return(sizeO(self) - clas->kize);
	return(sizeO(self)/clas->size);
	} $boot1(get_count);

method$(Char,ToString) {
	return Char_F("%s[%d]",kindO(self),_$(get_count));
	}

#undef class

CDictionary Signature_dictionary_dict=0;

CDictionary Signature_dictionary_unlocked(void) {
	if (!Signature_dictionary_dict) {
		Signature_dictionary_dict=newO(CDictionary);
		Dictionary_set_name(Signature_dictionary_dict,"The*Signature*Dictionary");
		Global_objectAddress_unlocked(&Signature_dictionary_dict);
		}
	return(Signature_dictionary_dict);
	}

void Signature_register(Char sig) {
	coda_lockit();
	Dict_set(Signature_dictionary_unlocked(),sig,sig);
	coda_unlock();
	}

Char Signature_fromString(char *str) {
	coda_lockit();
	Char sigy=Dict_sub(Signature_dictionary_unlocked(),str);
	coda_unlock();
	return(sigy);
	}

void codac_sig(pointer cmux,char *key,pointer data) {
	coda_lockit();
	CMux_KeyData(cmux,key,data);
	coda_unlock();

	Signature_register(key);
	}

Obj Memory_normalize(Obj obj) {
	if (!obj) return(obj);
	if (isOs(obj)) return(obj);
	return meta2obj( obj2meta0(obj) );
	}

Obj Memory_spindle(Obj obj,CodaCLASS* newClass) {
	if (!obj) return(0);
	if (isOs(obj)) return(0);
	CodaStructMeta *meta=obj2meta(obj);
	if (!meta->clas) return(0);
	CodaCLASS *base=baseClass(newClass);
	    if (baseClass(meta->clas)==base) return(obj);
	for(meta=obj2meta0(obj); meta; meta=Memory_metanext(meta)) {
		if (baseClass(meta->clas)==base) return meta2obj(meta);
		}
	return(0);
	}

void *ORespond3(Obj obj,char *sel,Obj *spindle,int noDie,CodaCLASS *superOf) {
	CodaCLASS *clas=0; CodaStructMeta *meta=0; Obj rootobj=obj;
	bool superfound=(superOf ? 0 : 1); bool clasOs=0;
	if (obj) {
		if (isOs(obj)) { clas=(&Isa_ConstChar); clasOs=1; }
		  else {
			meta=obj2meta0(obj);
			obj=meta2obj(meta); clas=meta->clas;
			}
		}
	if (!clas) clas=(&Isa_Void);
	void *data=0; char *diagstr=clas->kClass;
	for(int j=0;1;++j) {
		if (superfound) { data=CMux_Data4Key(clas->classObject,sel); if (data) break; }
		if (superOf==clas) superfound=1;
		if (meta && clas->bits!=bits_Trans) {
			meta=Memory_metanext(meta);
			if (meta) obj=meta2obj(meta);
			}
		clas=clas->superClass;
		if (!clas || (!meta && !clasOs)) {
			if (clas && clas->bits==bits_Root) {
				if (superfound) data=CMux_Data4Key(clas->classObject,sel);
				if (data) { obj=rootobj; break; }
				}
			if (spindle && !noDie) Die_("Class:%s does not respond to: %s, superOf: %s",diagstr,sel,
				(superOf ? superOf->kClass : "n/a"));
			break;
			}
		if (j>CodaMaxMeta) Die_("Circular Isa-Classes for Class: %s",diagstr);
		}
	if (spindle) *spindle=obj;
	return(noDie==2 ? obj : data);
	}

	static __thread int ToContainer_depth=0;
	enum { tocon_depth_max=16 };

static Char ToContainer_inner(Obj container) {
	void* hasele=OResponds(container,ToStringSub);
	void* hastos=OResponds(container,ToString);
	void* hasdel=OResponds(container,ToDelimiter);
	if (hasele && hasdel) {
		cleanO Array temp=newO(Array);
		Array_take(temp, obj_(ToDelimiter,container,1) );
		int nel=obj_(get_count,container);
		for(int j=0;j<nel;++j) {
			if (j) Array_take(temp, obj_(ToDelimiter,container,0) );
			Obj str=obj_(ToStringSub,container,j);
			Array_take(temp,str);
			}
		Array_take(temp, obj_(ToDelimiter,container,2) );
		Char blob=Array_Join(temp,0);
		return(blob ? blob : Os("?ToContainer-Overflow?") );
		}
	if (hasele) return obj_(ToStringSub,container,0);
	if (hastos) return obj_(ToString,container);
	return Os("?");
	}

static __thread Obj ToContainer_open[tocon_depth_max];

Char ToContainer(Obj container) {
	if (ToContainer_depth>=tocon_depth_max) return Os("?full?");
	Obj whole=normalO(container);
	if (whole) for(int j=0;j<ToContainer_depth;++j)
		if (ToContainer_open[j]==whole) return Os("<cycle>");
	ToContainer_open[ToContainer_depth++]=whole;

	Char text=ToContainer_inner(container);
	--ToContainer_depth;
	return(text);
	}

CDictionary Version_dictionary_dict=0;

CDictionary Version_dictionary_unlocked(void) {
	if (!Version_dictionary_dict) {
		Version_dictionary_dict=newO(CDictionary);
		Dictionary_set_name(Version_dictionary_dict,"The*Version*Dictionary");
		Global_objectAddress_unlocked(&Version_dictionary_dict);
		}
	return(Version_dictionary_dict);
	}

void Version_register(char *key,char *text) {
	coda_lockit();
	Dict_set(Version_dictionary_unlocked(),key,text);
	coda_unlock();
	}

void codac_versions(void) {
	coda_lockit();
	CDictionary dict=Version_dictionary_unlocked();
	for(Keyword key=Dictionary_scan(dict);key;key=Dictionary_next(key)) {
		fprintf(stderr,"%s: %s\n",key->word,(char *)key->item);
		}
	coda_unlock();
	}

#define class Void

CodaClassZeros(dtor,etor,itor,kize,ekeep); CodaClass_Root();
Coda_Class(Void,void,0);

method$(Char,Info) {
	if (!self) return Os("(0)");
	return Char_F("Void_[%d]=%p void*",Root_count(self),self);
	}

method$(int,get_count) { return sizeO(self); }

method$(Char,get_name) { return(0); (void)self; }

method$(Char,ToString) {
	if (!self) return Os("<Null>");
	return Char_F("Void[%d]",sizeO(self));
	}

#undef class

int Class_unregister(CodaCLASS *clas) {
	if (!clas) return(CodaUnreg_NotFound);
	coda_lockit();
	CDictionary dict=Class_dictionary_unlocked();
	int result=CodaUnreg_OK;
	if (Dict_sub(dict,clas->kClass)!=clas->classObject) result=CodaUnreg_NotFound;
	ei (clas->instances>0) result=CodaUnreg_Busy;
	  else for(Keyword key=Dictionary_scan(dict);key;key=Dictionary_next(key)) {
		CodaCLASS *other=classO(key->item);
		for(other=other->superClass;other;other=other->superClass)
			if (other==clas) { result=CodaUnreg_Subclassed; break; }
		if (result) break;
		}
	if (!result) {
		Dict_set(dict,clas->kClass,0);
		CMux_dtor(clas->classObject);
		if (clas->properties) { freeO(clas->properties); clas->properties=0; }
		}
	coda_unlock();
	return(result);
	}

int Signature_unregister(char *name) {
	coda_lockit();
	CDictionary sigs=Signature_dictionary_unlocked();
	Char sig=Dict_sub(sigs,name);
	int result=(sig ? 0 : CodaUnreg_NotFound);
	if (sig) for(Keyword key=Dictionary_scan(Class_dictionary_unlocked());key;key=Dictionary_next(key)) {
		if (CMux_Data4Key(classO(key->item)->classObject,sig)) { result=CodaUnreg_Busy; break; }
		}
	if (!result) Dict_set(sigs,name,0);
	coda_unlock();
	return(result);
	}

$FROZEN_DICT Pointer Dictionary_AllKeysC(Dictionary self) {
	int nel=Dictionary_count(self); if (nel<=0) return(0);
	Pointer vec=allocC(((size_t)nel+1)*sizeof(pointer));
	csKeyword *ptr=_ list;
	for(int j=nel-1;ptr && j>=0;ptr=ptr->nxt,--j)
		vec[j]=ptr->key;
	return(vec);
	}

Char $FORMAT12 Char_Fmax(char *cs,...) {
	char buf[4096]; va_list ap; va_start(ap,cs); int len=vsnprintf(buf,sizeof(buf),cs,ap); va_end(ap);
	if (len>=0 && len<(int)sizeof(buf)) return Char_Value(buf);

	int most=(int)Memory_alocO_max();
	int size=(len<0 ? (int)sizeof(buf) : len<most ? len+1 : most);

	Char text=newOC(Char,size); va_start(ap,cs); vsnprintf(text,size,cs,ap); va_end(ap);
	text[size-1]=0;

	return(text);
 	}

struct csKeyword_ *csKeyword_new(const char *key,pointer data) {
	size_t len=strlen(key);
	csKeyword *ptr=allocC(sizeof(csKeyword)+len+1);
	cs_blockCopy(ptr->key,key,len);
	ptr->data=data;
	return(ptr);
	}

int4 strlen_maxOdie(const char *string,const char *funstr,int extra) {

	size_t max=(size_t)Memory_alocO_max(),len=strnlen(string,max);
	if (len+extra>=max)
		Die_("%s; a string of %zu or more characters is too large for one object, extra %d",funstr,max,extra);

	return((int4)len);
	}

