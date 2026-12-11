#include "controls.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "demo.h"
static void tap(exs_controls *c,unsigned k){exs_black_key(c,k,true);exs_black_key(c,k,false);}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);size_t n=ftell(f);rewind(f);uint8_t *data=malloc(n);assert(data&&fread(data,1,n,f)==n);fclose(f);
 amen_engine e;assert(amen_init(&e,(amen_sample){data,n,DEMO_FRAMES},42));exs_controls c;exs_controls_init(&c,&e);
 for(unsigned row=0;row<2;row++)for(unsigned i=0;i<7;i++){exs_colored_key(&c,row,i,true);assert(e.held_slice==(row?i:i+7));}
 exs_black_key(&c,EXS_SHIFT,true);exs_colored_key(&c,1,0,true);assert(e.held_slice==14);exs_colored_key(&c,1,1,true);assert(e.held_slice==15);exs_black_key(&c,EXS_SHIFT,false);
 tap(&c,EXS_SNAPSHOT);assert(c.saved_valid);uint8_t pattern[16];memcpy(pattern,e.pattern,16);uint32_t pitch=e.increment;uint16_t bpm=e.bpm;
 amen_regenerate(&e,255);amen_tempo(&e,211);amen_pitch(&e,131072);exs_volume(&c,-1);tap(&c,EXS_MUTE);unsigned vol=c.volume;
 int16_t out[512];exs_controls_render(&c,out,512);uint32_t steps=e.steps;
 tap(&c,EXS_SNAPSHOT);assert(c.recall_stage==1);exs_controls_render(&c,out,512);
 assert(!c.saved_valid&&!c.recall_stage);assert(e.bpm==bpm&&e.increment==pitch&&!memcmp(e.pattern,pattern,16));assert(c.muted&&c.volume==vol&&e.playing&&e.steps>=steps);
 for(unsigned i=0;i<512;i++)assert(out[i]==0);
 exs_page_key(&c,EXS_SAMPLE);assert(c.page==EXS_SAMPLE);assert(!exs_fader(&c,1,0));assert(exs_fader(&c,1,40000));assert(e.increment>pitch);exs_page_key(&c,EXS_SAMPLE);assert(c.page==EXS_ROOT&&!c.pickup[1]);
 exs_black_key(&c,EXS_ROLL,true);assert(e.roll==2);exs_black_key(&c,EXS_FILL,true);assert(e.roll==4);exs_black_key(&c,EXS_FILL,false);assert(e.roll==2);exs_black_key(&c,EXS_ROLL,false);assert(e.roll==1);
 for(unsigned i=0;i<100;i++)exs_volume(&c,1);
 assert(c.volume==EXS_MASTER_LEVELS-1);
 for(unsigned i=0;i<100;i++)exs_volume(&c,-1);
 assert(c.volume==0);free(data);puts("PASS: 14+2 slices, snapshot recall, independent mute/master, pickup, performance keys");return 0;
}
