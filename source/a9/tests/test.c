#include "amen.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "demo.h"
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);size_t n=ftell(f);rewind(f);uint8_t *data=malloc(n);assert(data&&fread(data,1,n,f)==n);fclose(f);amen_sample sample={data,n,DEMO_FRAMES};amen_engine a,b;assert(amen_init(&a,sample,123));assert(amen_init(&b,sample,123));assert(!amen_init(&b,(amen_sample){data,n-1,DEMO_FRAMES},123));assert(amen_init(&b,sample,123));amen_regenerate(&a,155);amen_regenerate(&b,155);assert(memcmp(a.pattern,b.pattern,16)==0);int16_t out[480],other[480];unsigned long count=0;for(unsigned j=0;j<6000;j++){amen_render(&a,out,480);amen_render(&b,other,137);amen_render(&b,other+137,343);assert(memcmp(out,other,sizeof out)==0);for(unsigned i=0;i<480;i++)count+=out[i]!=0;}assert(count>1000);assert(a.steps==680);printf("PASS: deterministic 60 s; 680 steps at 170 BPM; block-size invariant; nonzero=%lu\n",count);
for(unsigned mode=0;mode<16;mode++){a.reverse=mode&1;a.freeze=mode&2;a.crush=mode&4;a.roll=(mode&8)?8:1;amen_pitch(&a,mode&1?65536/4:65536*4);for(unsigned j=0;j<100;j++)amen_render(&a,out,480);}a.playing=false;amen_render(&a,out,480);for(unsigned i=0;i<480;i++)assert(out[i]==0);printf("PASS: reverse / freeze / roll / crush / pitch extremes / stop\n");free(data);return 0;}
