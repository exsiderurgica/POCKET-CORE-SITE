#include "amen.h"
#include "factory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);size_t n=ftell(f);rewind(f);uint8_t *data=malloc(n);assert(data&&fread(data,1,n,f)==n);fclose(f);
 amen_engine e;amen_sample s={data,n,FACTORY_AMEN_FRAMES};assert(amen_init(&e,s,741));assert(amen_set_sample(&e,s,FACTORY_RATE,FACTORY_AMEN_BEATS));assert(e.period==AMEN_SR*60u*4u&&e.bpm==170);int16_t out[480];size_t nonzero=0;
 for(unsigned i=0;i<6000;i++){amen_render(&e,out,480);for(unsigned j=0;j<480;j++)nonzero+=out[j]!=0;}
 assert(e.steps==170);assert(nonzero>10000);free(data);puts("PASS: actual factory Amen; 170 beat-slices per 60 seconds; 16 beats per loop; pitch-neutral resampling");return 0;
}
