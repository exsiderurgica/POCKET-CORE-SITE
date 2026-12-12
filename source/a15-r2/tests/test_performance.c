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
 perf_pad(&p,6,true);assert(p.current.slice==0);next();assert(p.current.slice==25&&p.current.roll==1);
 unsigned voice=p.active_voice;
 for(unsigned i=1;i<=8;i++){next();assert(p.current.slice==24+(i+1u)%4u&&p.current.roll==1);if(i<3)assert(p.active_voice==voice);}
 perf_pad(&p,6,false);next();assert(p.current.slice==(p.next_step-1)%64);
 perf_pad(&p,2,true);perf_pad(&p,2,false);next();assert(p.current.slice==11);
 for(unsigned i=1;i<PERF_CUE_MIN_STEPS;i++){next();assert(p.current.slice==8+(i+3u)%4u&&p.current.roll==1);}
 next();assert(p.current.slice==(p.next_step-1)%64);
 perf_black(&p,P_PLAY,true);perf_black(&p,P_PLAY,false);unsigned steps=p.steps;render(48000);assert(p.steps==steps&&!p.playing&&fc==1);
 perf_black(&p,P_PLAY,true);perf_black(&p,P_PLAY,false);render(1);assert(p.current.slice==0&&fa==1&&p.playing);
 perf_functions(&p,2);perf_functions(&p,0);next();assert(p.current.sample==1);
 perf_functions(&p,4);render(2200);perf_functions(&p,0);next();assert(p.current.pitch==1);
 perf_functions(&p,12);perf_functions(&p,0);next();assert(p.current.pitch==0);
 perf_black(&p,P_DROP,true);next();assert(p.current.flags&P_SILENCE);perf_black(&p,P_DROP,false);
 /* Motion recorder: only input gestures, not resolved generated output. */
 init_playing(bank);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 next();assert(p.rec_state==P_RECORDING&&p.rec_count==1&&p.recorded[0].cue==-1);
 perf_pad(&p,6,true);perf_black(&p,P_REV,true);perf_fader(&p,1,12345);next();
 assert(p.recorded[1].cue==6&&p.recorded[1].pads==(1u<<6)&&p.recorded[1].fx==(1u<<P_REV)&&p.macro[1]==12345);
 perf_pad(&p,6,false);perf_black(&p,P_REV,false);next();
 assert(p.recorded[2].pads==0&&p.recorded[2].fx==0&&p.recorded[2].cue==-1);
 perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 for(unsigned i=0;i<16&&p.rec_state!=P_REPLAY;i++)next();
 assert(p.rec_state==P_REPLAY&&p.record_length==16&&p.rec_pos==1);
 perf_fader(&p,1,0);perf_pad(&p,10,true);perf_black(&p,P_ROLL,true);next();
 assert(p.current.slice==41&&p.current.roll==2&&(p.current.flags&P_REVERSE)&&p.macro[1]==0);
 perf_pad(&p,10,false);perf_black(&p,P_ROLL,false);
 while(p.rec_pos!=0)next();
 next();next();assert(p.current.slice==25&&(p.current.flags&P_REVERSE)&&p.macro[1]==0);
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
 init_playing(bank);
 perf_pad(&p,11,true);next();assert(p.current.slice==44);for(unsigned i=1;i<=6;i++){next();assert(p.current.slice==44+i%4u&&p.current.roll==1&&p.current.flags==0);}
 perf_black(&p,P_ROLL,true);next();assert(p.current.roll==2);perf_black(&p,P_FILL,true);next();assert(p.current.roll==4);perf_black(&p,P_FILL,false);next();assert(p.current.roll==2);perf_black(&p,P_ROLL,false);next();assert(p.current.roll==1);
 /* Dedicated SHIFT cannot emit an effect, and does not change pitch. */
 init_playing(bank);render(1);perf_black(&p,P_SHIFT,true);perf_functions(&p,4);perf_functions(&p,0);assert(p.bpm==171&&p.pitch_request==0);perf_functions(&p,8);perf_functions(&p,0);assert(p.bpm==170);perf_functions(&p,4);render(AMEN_SR);assert(p.bpm>171);perf_functions(&p,12);assert(p.bpm==170);perf_functions(&p,0);perf_black(&p,P_SHIFT,false);next();assert(p.current.roll==1&&p.current.flags==0&&p.pitch_request==0);
 /* Upper long fill and lower A8 roll are independently mapped. */
 init_playing(bank);perf_black(&p,P_LEGACY_ROLL,true);render(1);assert(p.current.slice==0&&p.current.roll==1);next();assert(p.current.slice==1);next();assert(p.current.slice==0);perf_black(&p,P_LEGACY_ROLL,false);perf_black(&p,P_LEGACY_FILL,true);next();assert(p.current.slice==0&&p.current.roll==1);perf_black(&p,P_LEGACY_FILL,false);
 /* Exact four retriggers with external MIDI, same selected slice. */
 assert(perf_init(&p,bank,tx,NULL));perf_black(&p,P_FILL,true);perf_midi_in(&p,P_MIDI_TRS,0xfa);perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.current.roll==4&&p.current.slice==0);
 unsigned v=p.active_voice;render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);render(354);assert(p.active_voice!=v);v=p.active_voice;render(352);perf_midi_in(&p,P_MIDI_TRS,0xf8);render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.active_voice!=v);v=p.active_voice;render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);render(354);assert(p.active_voice!=v);assert(p.steps==1&&p.current.slice==0);
 /* Velocity preview must not start transport; same slice, proportional level. */
 assert(perf_init(&p,bank,tx,NULL));perf_pad_velocity(&p,0,true,35);render(512);int low=0;
 for(unsigned i=0;i<160;i++){int v=out[i];if(v<0)v=-v;if(v>low)low=v;}
 assert(!p.playing&&p.steps==0);
 assert(perf_init(&p,bank,tx,NULL));perf_pad_velocity(&p,0,true,127);render(512);int high=0;
 for(unsigned i=0;i<160;i++){int v=out[i];if(v<0)v=-v;if(v>high)high=v;}
 assert(high>low&&low>0&&!p.playing&&p.steps==0);
 /* Sample changes are recorded on the quantized boundary and survive the loop. */
 init_playing(bank);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);next();
 perf_functions(&p,2);perf_functions(&p,0);next();assert(p.current.sample==1&&p.recorded[1].sample_event);
 perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 while(p.rec_state!=P_REPLAY)next();
 assert(p.current.sample==0);next();assert(p.current.sample==1);
 /* Hold REC layers new input, release keeps looping, tap clears. */
 perf_black(&p,P_REC,true);perf_pad(&p,5,true);perf_black(&p,P_REV,true);unsigned od=p.rec_pos;next();
 assert(p.recorded[od].cue==5&&(p.recorded[od].fx&(1u<<P_REV)));
 perf_pad(&p,5,false);perf_black(&p,P_REV,false);render(AMEN_SR/4u);perf_black(&p,P_REC,false);assert(p.rec_state==P_REPLAY);
 perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);assert(p.rec_state==P_STOPPED&&p.record_length==0);
 /* Stress every macro, all sample changes, all performance keys and tempo endpoints.
    No transport calls: exact phase and number of MIDI ticks must be invariant. */
 for(unsigned bpm=60;bpm<=200;bpm+=70){
  init_playing(bank);p.bpm=(uint16_t)bpm;f8=0;uint32_t ticks=p.clock_count;
  for(unsigned i=0;i<300;i++){
   perf_fader(&p,0,(uint16_t)(i*931u));perf_fader(&p,1,(uint16_t)(i*1739u));perf_fader(&p,2,(uint16_t)(i*3121u));
   perf_pad(&p,i%14,true);perf_black(&p,P_REV+(i%4),true);perf_black(&p,P_FILL,true);
   perf_functions(&p,2);perf_functions(&p,0);p.pitch_request=(int8_t)((int)(i%25)-12);
   render(4800);perf_pad(&p,i%14,false);perf_black(&p,P_REV+(i%4),false);perf_black(&p,P_FILL,false);
  }
  assert(p.playing&&p.clock_count-ticks==bpm*12u&&f8==bpm*12u&&p.steps==bpm*2u);
 }
 /* Mid-step tempo edits cannot change phase or the active slice duration.
    Sweep through native tempo, both extremes and rapid changes. */
 init_playing(bank);render(1);uint32_t old_phase=p.phase,old_ticks=p.clock_count;
 perf_black(&p,P_SHIFT,true);perf_functions(&p,4);perf_functions(&p,0);
 assert(p.bpm==171&&p.clock_bpm==170&&p.phase==old_phase);
 render(100);assert(p.clock_bpm==170&&p.clock_count==old_ticks);
 next();assert(p.clock_bpm==171);
 perf_black(&p,P_SHIFT,false);
 for(unsigned sample=0;sample<5;sample++){
  init_playing(bank);p.selected=(uint8_t)sample;
  for(unsigned i=0;i<120;i++){
   unsigned target=(i%3==0)?60u:(i%3==1)?200u:169u+(i%3);
   p.bpm=(uint16_t)target;
   unsigned prior_voice=p.active_voice;
   uint32_t prior_decodes=p.voice[prior_voice].decode_count;
   next();assert(p.clock_bpm==target&&p.playing&&p.current.sample==sample);
   assert(p.clock_count==1u+6u*(p.steps-1u));
   perf_voice *a=&p.voice[p.active_voice];
   /* Repitch reuses the same voice across adjacent slices, so the
      decode counter is cumulative until a genuine cue retrigger. */
   uint32_t baseline=p.active_voice==prior_voice?prior_decodes:0u;
   assert(a->active&&a->decode_count>=baseline&&a->decode_count-baseline<128u);
   render(200);
   assert(a->decode_count-baseline<128u);
  }
 }
 /* Slow repitch stays active and uses a bounded cache. */
 init_playing(bank);p.bpm=60;render(1);unsigned av=p.active_voice;
 render(11000);assert(p.active_voice==av&&p.voice[av].active&&p.voice[av].increment>0);
 assert(p.voice[av].decode_count<128u);
 /* Two and three held keys concatenate full four-step phrases; no reset. */
 init_playing(bank);perf_pad(&p,6,true);perf_pad(&p,2,true);perf_pad(&p,10,true);
 for(unsigned i=0;i<24;i++){
  next();unsigned origins[3]={24,8,40};
  assert(p.current.slice==origins[(i/4u)%3u]+i%4u);
  assert(p.steps==i+1u&&p.next_step==i+1u&&p.clock_count==1u+6u*i);
 }
 perf_pad(&p,2,false);perf_pad(&p,6,false);perf_pad(&p,10,false);
 next();assert(p.current.slice==(p.next_step-1u)%64u);
 init_playing(bank);perf_pad(&p,2,true);perf_pad(&p,6,true);
 for(unsigned i=0;i<16;i++){next();assert(p.current.slice==(i/4u%2u?24u:8u)+i%4u);}
 /* Repitch speed scales directly with BPM, preserving native pitch at 170. */
 init_playing(bank);p.bpm=100;render(1);uint32_t slow=p.voice[p.active_voice].increment;
 init_playing(bank);p.bpm=200;render(1);uint32_t fast=p.voice[p.active_voice].increment;
 assert(slow>0&&fast>=slow*2u-2u&&fast<=slow*2u+2u);
 /* OCT +12 doubles playback speed without altering the transport. */
 init_playing(bank);p.bpm=100;p.pitch_request=12;render(1);
 assert(p.voice[p.active_voice].increment==slow*2u);
 /* Adding and removing held keys retains the chronological order. */
 init_playing(bank);perf_pad(&p,9,true);perf_pad(&p,1,true);
 next();assert(p.current.slice==36);
 perf_pad(&p,5,true);
 for(unsigned i=1;i<4;i++){next();assert(p.current.slice==36u+i);}
 next();assert(p.current.slice==4);
 perf_pad(&p,1,false);
 for(unsigned i=1;i<4;i++){next();assert(p.current.slice==4u+i);}
 next();assert(p.current.slice==20);
 perf_pad(&p,1,true);
 for(unsigned i=1;i<4;i++){next();assert(p.current.slice==20u+i);}
 next();assert(p.current.slice==4);
 next();next();next();next();assert(p.current.slice==36);
 /* Capture pad order as well as held mask and replay it faithfully. */
 init_playing(bank);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 perf_pad(&p,6,true);perf_pad(&p,2,true);perf_pad(&p,10,true);next();
 assert(p.recorded[0].pad_count==3&&p.recorded[0].pad_order[0]==6&&p.recorded[0].pad_order[1]==2&&p.recorded[0].pad_order[2]==10);
 for(unsigned i=1;i<16;i++)next();
 perf_pad(&p,6,false);perf_pad(&p,2,false);perf_pad(&p,10,false);
 perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 next();assert(p.rec_state==P_REPLAY&&p.record_length==16&&p.current.slice==24);
 for(unsigned i=1;i<12;i++){next();unsigned order[3]={24,8,40};assert(p.current.slice==order[i/4u]+i%4u);}
 /* Loop capture is intact even if the current arp phase straddles the boundary. */
 for(unsigned i=0;i<16;i++)next();
 assert(p.recorded[0].pad_order[0]==6&&p.recorded[0].pad_order[1]==2);
 /* A15: live controls modify captured arps, never their recorded data. */
 init_playing(bank);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 perf_pad(&p,6,true);perf_pad(&p,2,true);
 next();perf_fader(&p,0,65535);uint32_t arp_rng=p.random;next();assert(p.random!=arp_rng&&p.macro[0]==65535);
 for(unsigned i=2;i<16;i++)next();
 perf_pad(&p,6,false);perf_pad(&p,2,false);perf_black(&p,P_REC,true);perf_black(&p,P_REC,false);
 perf_fader(&p,0,0);next();assert(p.rec_state==P_REPLAY&&p.current.slice==24&&p.macro[0]==0);
 perf_motion saved[PERF_RECORD_STEPS];memcpy(saved,p.recorded,sizeof saved);
 perf_fader(&p,1,65535);arp_rng=p.random;next();assert(p.random!=arp_rng&&p.macro[1]==65535);
 perf_fader(&p,1,0);perf_fader(&p,2,65535);
 unsigned gated=0;for(unsigned i=0;i<32;i++){next();if(p.current.flags&P_SILENCE)gated++;assert(p.macro[2]==65535);}
 assert(gated==8&&memcmp(saved,p.recorded,sizeof saved)==0);
 perf_fader(&p,2,0);for(unsigned i=0;i<16;i++){next();assert(!(p.current.flags&P_SILENCE));}
 assert(p.clock_count==1u+6u*(p.steps-1u));
 /* Fill retrigger continuity: exact external clock, no trigger displacement. */
 assert(perf_init(&p,bank,tx,NULL));perf_black(&p,P_LEGACY_FILL,true);perf_midi_in(&p,P_MIDI_TRS,0xfa);perf_midi_in(&p,P_MIDI_TRS,0xf8);
 for(unsigned i=0;i<5;i++){render(706);perf_midi_in(&p,P_MIDI_TRS,0xf8);}
 render(706);int32_t prior_mix=p.last_mix;perf_midi_in(&p,P_MIDI_TRS,0xf8);assert(p.steps==2&&p.fill_declick_pending);render(1);assert(p.last_mix==prior_mix&&p.fill_declick_left==PERF_FILL_DECLICK-1u);render(PERF_FILL_DECLICK);assert(!p.fill_declick_left);
 /* Small positive OCT offsets must not repeat a tiny slice tail before
    the next quantized step; negative offsets and roll bounds stay intact. */
 for(int pitch=1;pitch<=3;pitch++){
  init_playing(bank);p.pitch_request=(int8_t)pitch;render(1);
  perf_voice *pv=&p.voice[p.active_voice];uint32_t slice_end=bank[0].pcm.frames/(bank[0].beats*4u);
  assert(pv->end==bank[0].pcm.frames&&pv->begin==0u);
  render(4200);assert(p.steps==1&&pv->active&&pv->age==4201u&&(pv->pos>>16)>slice_end);
  next();assert(p.steps==2&&p.clock_count==7&&p.current.pitch==pitch);
 }
 for(int pitch=-2;pitch<=2;pitch++){
  init_playing(bank);p.pitch_request=(int8_t)pitch;perf_black(&p,P_ROLL,true);render(1);
  assert(p.voice[p.active_voice].end==bank[0].pcm.frames/(bank[0].beats*4u));
 }
 init_playing(bank);render(1);p.pitch_request=1;next();assert(p.current.pitch==1);p.pitch_request=0;next();assert(p.current.pitch==0&&p.clock_count==13);
 /* Both C pads: phrase wrap must preserve timing and be de-clicked.
    Test all samples at their native tempo with external clock. */
 for(unsigned sample=0;sample<5;sample++)for(unsigned pad=0;pad<=7;pad+=7){
  assert(perf_init(&p,bank,tx,NULL));p.selected=(uint8_t)sample;perf_pad(&p,pad,true);
  perf_midi_in(&p,P_MIDI_TRS,0xfa);perf_midi_in(&p,P_MIDI_TRS,0xf8);
  unsigned origin=pad*bank[sample].beats*4u/16u;
  assert(p.current.slice==origin);
  for(unsigned i=1;i<=48;i++){
   render(706);int32_t before=p.last_mix;perf_midi_in(&p,P_MIDI_TRS,0xf8);
   if(i%24u==0){assert(p.current.slice==origin&&p.fill_declick_pending);render(1);assert(p.last_mix==before);}
   assert(p.clock_count==i+1u&&p.steps==i/6u+1u);
  }
 }
 /* A15 phase: all four offsets, all pads, all samples; no clock changes. */
 for(unsigned sample=0;sample<5;sample++)for(unsigned pad=0;pad<PERF_PADS;pad++)for(unsigned offset=0;offset<4;offset++){
  init_playing(bank);p.selected=(uint8_t)sample;
  for(unsigned i=0;i<offset;i++)next();
  perf_pad(&p,pad,true);next();unsigned n=bank[sample].beats*4u,origin=pad*n/16u;
  assert(p.current.slice==(origin+offset)%n&&p.clock_count==1u+offset*6u);
  for(unsigned i=1;i<5;i++){next();assert(p.current.slice==(origin+(offset+i)%4u)%n);}
  perf_pad(&p,pad,false);next();assert(p.current.slice==(p.next_step-1u)%n);
 }
 /* Join ordered arp mid-beat: the first member uses the global offset,
    next member starts at the next global quarter. */
 init_playing(bank);next();perf_pad(&p,6,true);perf_pad(&p,2,true);
 for(unsigned i=1;i<4;i++){next();assert(p.current.slice==24+i);}
 next();assert(p.current.slice==8);assert(p.clock_count==25);
 /* Real DROP rests: no active voice, no PCM cursor/decodes after entry,
    no recovery of skipped steps, even when fader and manual mute overlap. */
 init_playing(bank);perf_fader(&p,2,65535);
 for(unsigned i=0;i<12;i++)next();
 next();assert(p.current.flags&P_SILENCE&&p.resting&&!p.voice[0].active&&!p.voice[1].active&&p.fade==0);
 uint64_t pos0=p.voice[0].pos,pos1=p.voice[1].pos;uint32_t dec0=p.voice[0].decode_count,dec1=p.voice[1].decode_count;
 render(200);assert(!p.last_mix&&p.voice[0].pos==pos0&&p.voice[1].pos==pos1&&p.voice[0].decode_count==dec0&&p.voice[1].decode_count==dec1);
 for(unsigned i=13;i<16;i++){next();assert(p.resting&&!p.voice[0].active&&!p.voice[1].active);}
 next();assert(!p.resting&&p.current.slice==16&&p.clock_count==97);
 init_playing(bank);perf_black(&p,P_FILL,true);next();render(400);uint32_t before_steps=p.steps;uint32_t before_clock=p.clock_count;
 perf_black(&p,P_DROP,true);assert(p.resting&&!p.voice[0].active&&!p.voice[1].active&&!p.roll_pending&&p.steps==before_steps&&p.clock_count==before_clock);
 render(200);assert(p.last_mix==0);perf_black(&p,P_DROP,false);render(500);assert(p.resting&&!p.voice[0].active&&!p.voice[1].active);
 next();assert(!p.resting&&p.current.slice==1&&p.clock_count==7);
 perf_black(&p,P_DROP,true);next();assert(p.resting&&p.current.flags&P_SILENCE);
 perf_black(&p,P_DROP,false);next();assert(!p.resting&&p.current.slice==3&&p.clock_count==19);
 free(b);puts("PASS: quantized pads, restart, five samples, pitch chord, drop, 64-step motion recorder, live override and clear, MIDI source lock/transport/24PPQN, update chord and 60s timing");return 0;
}
