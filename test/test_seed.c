// The seed of the default dictionary hash.  Run by:  make check
// Includes the library itself, to reach hash_seed_val.
#include "../coda-c.c"
#if _WIN32
  #include <windows.h>
#endif

static int failed;
static void check(bool ok,const char *name) {
	printf("%s   %s\n",(ok ? "ok    " : "not ok"),name);
	if (!ok) failed=1;
	}

static Dictionary early;            // filled and hashed before the library's own $boot has run
static bool earlyWasFirst;

static __attribute__((constructor(101))) void fill_early(void) {
	earlyWasFirst=(hash_seed_val==0);
	early=newO(Dictionary);
	for(int j=0;j<100;++j) { char key[16]; snprintf(key,sizeof(key),"key_%d",j); Dictionary_setKey(early,key,Os("x")); }
	}

static bool early_keys_found(void) {
	if (!early->mux.hasher) return 0;
	for(int j=0;j<100;++j) {
		char key[16]; snprintf(key,sizeof(key),"key_%d",j);
		if (!Dictionary_subKey(early,key)) return 0;
		}
	return Dictionary_count(early)==100;
	}

// The longest search in a dictionary of 500 keys that all share a slot under one seed, built under another.
static int longest_search(uint32_t chosenFor,uint32_t usedWith) {
	uint32_t keep=hash_seed_val;
	cleanO Dictionary dict=newO(Dictionary);
	for(int j=0,found=0;found<500;++j) {
		char key[16]; snprintf(key,sizeof(key),"%d",j);
		hash_seed_val=chosenFor;
		if (hash_FNVmixSeed(key)&1023) continue;
		hash_seed_val=usedWith;
		Dictionary_setKey(dict,key,Os("x")); ++found;
		}
	hash_seed_val=keep;
	return dict->mux.maxHop;
	}

// 4096 keys that all collide in plain FNV-1a. The seed picks the multiplier: one that only changed the
// starting value would leave them colliding for some values of its low byte. So try 256 seeds, one for
// each low byte, with the other bits spread out.
static int most_that_collide(void) {
	static const char *part[12][2]={
		{"gmkkqulp","ixrrwlfd"},{"vdzcquzl","vzlymqaw"},{"qbnzlwuf","ysdusjgx"},{"nvoifqik","uikplpoa"},
		{"cctdpsfb","cqtngnnv"},{"dyagpcyd","oywpored"},{"ansptarw","jqzbhogi"},{"feyxyayn","vcawlyna"},
		{"ivvnzqbj","xjekwdla"},{"buqqhxkd","njhodnbc"},{"jkdvonzs","zhxlntpa"},{"akelmmqb","bnfxgsdp"} };
	static char keys[4096][12*8+1];
	for(int j=0;j<4096;++j) for(int k=0;k<12;++k) memcpy(&keys[j][k*8],part[k][(j>>k)&1],8);
	uint32_t keep=hash_seed_val; int most=0;
	for(uint32_t low=0;low<256;++low) {
		hash_seed_val=(low*0x9E3779B1u & ~255u) | 256 | low;     // never 0, which would choose a new seed
		uint32_t first=hash_FNVmixSeed(keys[0]); int same=0;
		for(int j=0;j<4096;++j) same += (hash_FNVmixSeed(keys[j])==first);
		if (same>most) most=same;
		}
	hash_seed_val=keep;
	return most;
	}

static bool differs_between_runs(const char *program) {
	char command[4096],first[64]="",line[64];
	bool differs=0;
	snprintf(command,sizeof(command),"\"%s\" print",program);
	for(int j=0;j<5;++j) {
#if _WIN32
		// Wine loads every run at the same address. That leaves the time, and the multiplier drops its
		// low three bits, so it changes every 8 seconds. Windows itself should not need the wait.
		if (j==4 && !differs) Sleep(9000);
#endif
		FILE *run=popen(command,"r"); if (!run) return 0;
		bool got=(fgets(line,sizeof(line),run)!=0);
		if (pclose(run)!=0 || !got) return 0;
		if (j==0) strcpy(first,line);
		  else if (strcmp(first,line)) differs=1;
		}
	return differs;
	}

int main(int argc,char **argv) {
	if (argc>1) { printf("%08x\n",hash_FNVmixSeed("key")); freeO(early); return 0; }
	check(hash_seed_val!=0,"test_seed_set_before_main");
	check(earlyWasFirst && early_keys_found(),"test_seed_dictionary_hashed_before_boot");
	check(differs_between_runs(argv[0]),"test_seed_differs_between_runs");
	check(longest_search(12345,12345)>=499,"test_seed_chosen_keys_collide_under_their_seed");
	check(longest_search(12345,hash_seed_val)<100,"test_seed_chosen_keys_harmless_under_another");
	check(most_that_collide()<=4,"test_seed_old_colliding_keys_harmless_under_256_seeds");
	freeO(early);
	return failed;
	}
