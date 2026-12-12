#include "performance_bank.h"
#include "performance_bank_generated.h"
extern const uint8_t bank_start[] asm("_binary_performance_bank_bin_start");
extern const uint8_t bank_end[] asm("_binary_performance_bank_bin_end");
bool exs_performance_bank(perf_sample out[PERF_SAMPLES]){
 size_t len=(size_t)(bank_end-bank_start);if(len!=PERF_BANK_BYTES)return false;
 for(unsigned i=0;i<PERF_SAMPLES;i++){const perf_entry *e=&perf_entries[i];if(e->offset>len||e->bytes>len-e->offset)return false;out[i]=(perf_sample){.pcm={bank_start+e->offset,e->bytes,e->frames},.beats=e->beats};}
 return true;
}
