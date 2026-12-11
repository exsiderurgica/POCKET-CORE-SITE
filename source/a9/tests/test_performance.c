#include "performance.h"
#include "performance_bank_generated.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned f8,fa,fc;
static void tx(void *unused,uint8_t b,uint8_t dest){(void)unused;assert(dest>0&&dest<=3);if(b==0xf8)f8++;else if(b==0xfa)fa++;else if(b==0xfc)fc++;}
static perf_engine p;
static int16_t out[160];
static void render(unsigned n){while(n){unsigned z=n<160?n:160;perf_render(&p,out,z);n-=z;}}
static void next(void){uint32_t old=p.steps;for(unsigned i=0;i<1000&&p.steps==old;i++)render(160);assert(p.steps==old+1);}
static void init_playing(const perf_sample *bank){assert(perf_init(&p,bank,tx,NULL));perf_black(&p,P_PLAY,true);perf_black(&p,P_PLAY,false);fa--;}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);uint8_t *b=malloc(PERF_BANK_BYTES);assert(b&&fread(b,1,PERF_BANK_BYTES,f)==PERF_BANK_BYTES);fclose(f);
 perf_sample bank[5];for(unsigned i=0;i<5;i++){const perf_entry *e=&perf_entries[i];bank[i]=(perf_sample){.pcm={b+e->offset,e->bytes,e->frames},.beats=e->beats};}
 assert(perf_init(&p,bank,tx,NULL));render(AMEN_SR);assert(!p.playing&&p.steps==0&&fa==0);
 perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(!p.playing&&p.steps==0);
 init_playing(bank);render(1);assert(p.steps==1&&p.current.slice==0);
 perf_pad(&p,6,true);assert(p.current.slice==0);next();assert(p.current.slice==24&&p.current.roll==1);
 unsigned voice=p.active_voice;
 for(unsigned i=1;i<=8;i++){next();assert(p.current.slice==24+i%4u&&p.current.roll==1);if(i<4)assert(p.active_voice==voice);}
 perf_pad(&p,6,false);next();assert(p.current.slice==(p.next_step-1)%64);
 perf_pad(&p,2,true);perf_pad(&p,2,false);next();assert(p.current.slice==8);
 for(unsigned i=1;i<PERF_CUE_MIN_STEPS;i++){next();assert(p.current.slice==8+i&&p.current.roll==1);}
 next();assert(p.current.slice==(p.next_step-1)%64);
 perf_black(&p,P_PLAY,true);perf_black(&p,P_PLAY,false);unsigned steps=p.steps;render(48000);assert(p.steps==steps&&!p.playing&&fc==1);
 perf_black(&p,P_PLAY,true);perf_black(&p,P_PLAY,false);render(1);assert(p.current.slice==0&&fa==1&&p.playing);
 perf_functions(&p,2);perf_functions(&p,0);next();assert(p.current.sample==1);
 perf_functions(&p,4);render(2200);perf_functions(&p,0);next();assert(p.current.pitch==1);
 perf_functions(&p,12);perf_functions(&p,0);next();assert(p.current.pitch==0);
 perf_black(&p,P_DROP,true);next();assert(p.current.flags&P_SILENCE);perf_black(&p,P_DROP,false);
 /* Motion recorder: only input gestures, not resolved generated output. */
 init_playing(bank);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 next();assert(p.rec_state==P_RECORDING&&p.rec_count==1&&p.recorded[0].cue==-1&&p.recorded[0].macro_mask==0);
 perf_pad(&p,6,true);perf_black(&p,P_REV,true);perf_fader(&p,1,12345);next();
 assert(p.recorded[1].cue==6&&p.recorded[1].pads==(1u<<6)&&p.recorded[1].fx==(1u<<P_REV)&&p.recorded[1].macro_mask==2&&p.recorded[1].macro[1]==12345);
 perf_pad(&p,6,false);perf_black(&p,P_REV,false);next();
 assert(p.recorded[2].pads==0&&p.recorded[2].fx==0&&p.recorded[2].cue==-1);
 perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 for(unsigned i=0;i<16&&p.rec_state!=P_REPLAY;i++)next();
 assert(p.rec_state==P_REPLAY&&p.record_length==16&&p.rec_pos==1);
 perf_fader(&p,1,0);perf_pad(&p,10,true);perf_black(&p,P_ROLL,true);next();
 assert(p.current.slice==40&&p.current.roll==2&&(p.current.flags&P_REVERSE)&&p.macro[1]==0&&p.rec_override==2);
 perf_pad(&p,10,false);perf_black(&p,P_ROLL,false);
 while(p.rec_pos!=0)next();
 next();next();assert(p.current.slice==24&&(p.current.flags&P_REVERSE)&&p.macro[1]==0&&p.rec_override==0);
 perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);assert(p.rec_state==P_STOPPED);
 perf_black(&p,P_REC,true);render(AMEN_SR*3u/2u+1u);assert(p.record_length==0&&p.rec_state==P_STOPPED);perf_black(&p,P_REC,false);assert(p.rec_state==P_STOPPED);
 /* No gestures: playback must not freeze RNG or replace live macros. */
 init_playing(bank);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 for(unsigned i=0;i<65;i++){next();}assert(p.rec_state==P_REPLAY&&p.record_length==64);
 perf_fader(&p,0,65535);uint32_t seed=p.random;for(unsigned i=0;i<16;i++){next();}assert(p.random!=seed&&p.macro[0]==65535);
 perf_midi_in(&p,P_MIDI_TRS,0xfa);assert(p.external==P_MIDI_TRS&&p.next_step==0);
 steps=p.steps;perf_midi_in(&p,P_MIDI_USB,0xf8);assert(p.steps==steps);perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.steps==steps+1&&p.current.slice==0);
 for(unsigned i=0;i<5;i++)perf_midi_in(&p,P_MIDI_TRS,0xf8);
 assert(p.steps==steps+1);perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.steps==steps+2);
 perf_midi_in(&p,P_MIDI_TRS,0xfc);assert(!p.playing);render(AMEN_SR);assert(p.external==P_MIDI_TRS);render(1);assert(!p.external);
 perf_volume_keys(&p,true,true);render(AMEN_SR*4u);perf_volume_keys(&p,true,true);assert(p.update_request);
 init_playing(bank);f8=0;render(AMEN_SR*60u);assert(p.steps==680&&f8==4080);
 init_playing(bank);perf_fader(&p,1,65535);unsigned fills=0,pitched=0,changed=0;for(unsigned i=0;i<128;i++){next();if(p.current.roll>1)fills++;if(p.current.pitch)pitched++;if(p.current.slice!=(p.next_step-1)%64)changed++;assert(!(p.current.flags&(P_REVERSE|P_SILENCE))&&p.current.roll<=2);}assert(fills&&pitched&&changed);
 init_playing(bank);perf_fader(&p,2,65535);unsigned drops=0;for(unsigned i=0;i<64;i++){next();assert(p.current.roll==1);assert(!(p.current.flags&P_REVERSE));assert(p.current.slice==(p.next_step-1)%64);if(p.current.flags&P_SILENCE)drops++;}assert(drops==16);
 init_playing(bank);perf_fader(&p,0,65535);unsigned jumps=0;for(unsigned i=0;i<32;i++){next();if(p.current.slice!=(p.next_step-1)%64)jumps++;}assert(jumps>=12);
 init_playing(bank);perf_fader(&p,0,65535);perf_fader(&p,1,65535);perf_fader(&p,2,65535);
 perf_pad(&p,11,true);next();assert(p.current.slice==44);for(unsigned i=1;i<=6;i++){next();assert(p.current.slice==44+i%4u&&p.current.roll==1&&p.current.flags==0);}
 perf_black(&p,P_ROLL,true);next();assert(p.current.roll==2);perf_black(&p,P_FILL,true);next();assert(p.current.roll==4);perf_black(&p,P_FILL,false);next();assert(p.current.roll==2);perf_black(&p,P_ROLL,false);next();assert(p.current.roll==1);
 /* Dedicated SHIFT cannot emit an effect, and does not change pitch. */
 init_playing(bank);render(1);perf_black(&p,P_SHIFT,true);perf_functions(&p,4);perf_functions(&p,0);assert(p.bpm==171&&p.pitch_request==0);perf_functions(&p,8);perf_functions(&p,0);assert(p.bpm==170);perf_functions(&p,4);render(AMEN_SR);assert(p.bpm>171);perf_functions(&p,12);assert(p.bpm==170);perf_functions(&p,0);perf_black(&p,P_SHIFT,false);next();assert(p.current.roll==1&&p.current.flags==0&&p.pitch_request==0);
 /* Upper long fill and lower A8 roll are independently mapped. */
 init_playing(bank);perf_black(&p,P_LEGACY_ROLL,true);render(1);assert(p.current.slice==0&&p.current.roll==1);next();assert(p.current.slice==1);next();assert(p.current.slice==0);perf_black(&p,P_LEGACY_ROLL,false);perf_black(&p,P_LEGACY_FILL,true);next();assert(p.current.slice==0&&p.current.roll==1);perf_black(&p,P_LEGACY_FILL,false);
 /* Exact four retriggers with external MIDI, same selected slice. */
 assert(perf_init(&p,bank,tx,NULL));perf_black(&p,P_FILL,true);perf_midi_in(&p,P_MIDI_TRS,0xfa);perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.current.roll==4&&p.current.slice==0);
 unsigned v=p.active_voice;render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);render(354);assert(p.active_voice!=v);v=p.active_voice;render(352);perf_midi_in(&p,P_MIDI_TRS,0xf8);render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.active_voice!=v);v=p.active_voice;render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);render(354);assert(p.active_voice!=v);assert(p.steps==1&&p.current.slice==0);
 free(b);puts("PASS: quantized pads, restart, five samples, pitch chord, drop, 64-step motion recorder, live override and clear, MIDI source lock/transport/24PPQN, update chord and 60s timing");return 0;
}
