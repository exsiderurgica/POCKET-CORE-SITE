#include "performance.h"
#include <string.h>
static const int32_t gains[25]={0,44,58,78,104,138,184,246,328,437,583,777,1036,1382,1843,2457,3277,4370,5827,7770,10362,13818,18426,24572,32767};
static const uint32_t semitone[25]={32768,34716,36781,38968,41285,43740,46341,49097,52016,55109,58386,61858,65536,69433,73562,77936,82570,87480,92682,98193,104032,110218,116772,123715,131072};
static unsigned rng(perf_engine *p){uint32_t x=p->random;x^=x<<13;x^=x>>17;x^=x<<5;return p->random=x;}
static bool key(const perf_engine *p,unsigned k){return (p->down&(1u<<k))!=0;}
static uint32_t fx_mask(void){return (1u<<P_REV)|(1u<<P_LEGACY_ROLL)|(1u<<P_LEGACY_FILL)|(1u<<P_FREEZE)|(1u<<P_DROP)|(1u<<P_ROLL)|(1u<<P_FILL);}
static void rec_clear(perf_engine *p){p->rec_state=P_STOPPED;p->rec_count=p->rec_pos=p->record_length=p->rec_touched=p->rec_override=0;}
static bool chance(perf_engine *p,uint16_t v){return v!=0&&(rng(p)&65535u)<v;}
static void emit(perf_engine *p,uint8_t b,uint8_t dest){if(p->send&&dest)p->send(p->send_ctx,b,dest);}
static void start(perf_engine *p){p->playing=true;p->roll_pending=false;p->next_step=0;p->subtick=0;p->phase=PERF_CLOCK_DEN;p->pad_pending=-1;p->manual_left=0;p->manual_cursor=0;p->rec_pos=0;p->rec_override=0;p->fx_pending=0;p->started=false;}
static void stop(perf_engine *p){if(!p->playing)return;p->playing=false;p->roll_pending=false;p->fade=PERF_XFADE;p->voice[1-p->active_voice]=p->voice[p->active_voice];p->voice[p->active_voice].active=false;}
bool perf_init(perf_engine *p,const perf_sample bank[PERF_SAMPLES],perf_tx send,void *ctx){
 memset(p,0,sizeof(*p));
 for(unsigned i=0;i<PERF_SAMPLES;i++){const amen_sample *s=&bank[i].pcm;if(!s->data||s->frames<64||s->bytes%EXS_BLOCK_BYTES||((uint64_t)s->frames+EXS_BLOCK_FRAMES-1)/EXS_BLOCK_FRAMES!=s->bytes/EXS_BLOCK_BYTES||!bank[i].beats||bank[i].beats>16)return false;p->bank[i]=bank[i];}
 p->send=send;p->send_ctx=ctx;p->random=741;p->bpm=170;p->clock_interval=(PERF_CLOCK_DEN+170u*12u)/(170u*24u);p->volume=23;p->gain=0;p->pad_pending=p->last_pad=-1;p->playing=false;return true;
}
void perf_black(perf_engine *p,unsigned k,bool pressed){
 if(k>P_SHIFT)return;
 uint32_t mask=1u<<k;if(pressed==key(p,k))return;
 if(pressed)p->down|=mask;else p->down&=~mask;
 if(k==P_SHIFT&&!pressed&&p->oct_mode==2){
  /* Stop tempo repeat when SHIFT is released; do not reinterpret a held OCT as pitch. */
  if(p->bpm_repeat&&!p->bpm_repeated){int bpm=(int)p->bpm+p->bpm_delta;p->bpm=(uint16_t)(bpm<60?60:bpm>200?200:bpm);}
  p->bpm_repeat=false;p->oct_block=true;
 }
 if(k==P_REC){
  if(pressed){p->rec_pressed_at=p->frames;p->rec_long=false;return;}
  if(p->rec_long||(uint32_t)(p->frames-p->rec_pressed_at)>=AMEN_SR*3u/2u){rec_clear(p);return;}
  switch(p->rec_state){
   case P_STOPPED:p->rec_state=P_ARMED;p->rec_touched=0;break;
   case P_ARMED:p->rec_state=P_STOPPED;break;
   case P_RECORDING:p->rec_state=P_CLOSING;break;
   case P_REPLAY:p->rec_state=P_STOPPED;p->rec_override=0;break;
   default:break;
  }return;
 }
 if(!pressed)return;
 if(mask&fx_mask())p->fx_pending|=mask;
 if(k==P_PLAY){if(p->playing){stop(p);emit(p,0xfc,P_MIDI_BOTH);}else{start(p);emit(p,0xfa,P_MIDI_BOTH);}return;}
}
void perf_pad(perf_engine *p,unsigned k,bool pressed){
 if(k>=PERF_PADS)return;
 uint32_t b=1u<<k;
 if(pressed){if(!(p->pads&b)){p->pad_pending=(int8_t)k;p->last_pad=(int8_t)k;}p->pads|=b;}
 else{p->pads&=~b;if(p->last_pad==(int8_t)k){p->last_pad=-1;for(int i=(int)PERF_PADS-1;i>=0;i--)if(p->pads&(1u<<i)){p->last_pad=(int8_t)i;break;}}}
}
static void bpm_adjust(perf_engine *p,int delta){int bpm=(int)p->bpm+delta;p->bpm=(uint16_t)(bpm<60?60:bpm>200?200:bpm);}
void perf_functions(perf_engine *p,uint8_t mask){
 uint8_t changed=mask&~p->functions,oct=mask&12u,old=p->functions&12u;
 if(changed&1u)p->selected=(p->selected+PERF_SAMPLES-1)%PERF_SAMPLES;
 if(changed&2u)p->selected=(p->selected+1)%PERF_SAMPLES;
 /* Lock meaning at first OCT press; never reinterpret an already-held OCT. */
 if(!old&&oct){p->oct_mode=key(p,P_SHIFT)?2:1;p->oct_block=false;}
 if(oct==12u&&!p->oct_block){
  p->pitch_pending=false;p->bpm_repeat=false;p->pitch_chord=true;p->oct_block=true;
  if(p->oct_mode==2)p->bpm=170;else p->pitch_request=0;
 }else if(oct&&!old&&!p->oct_block){
  int8_t delta=oct==4u?1:-1;
  if(p->oct_mode==2){p->bpm_delta=delta;p->bpm_due=p->frames+AMEN_SR/25u;p->bpm_repeat=true;p->bpm_repeated=false;}
  else{p->pitch_delta=delta;p->pitch_due=p->frames+AMEN_SR/25u;p->pitch_pending=true;}
 }
 if(!oct){
  if(p->bpm_repeat&&!p->bpm_repeated)bpm_adjust(p,p->bpm_delta);
  p->bpm_repeat=false;p->pitch_chord=false;p->oct_block=false;p->oct_mode=0;
 }
 p->functions=mask;
}
void perf_volume(perf_engine *p,int d){int n=(int)p->volume+d;p->volume=(uint8_t)(n<0?0:n>24?24:n);}
void perf_volume_keys(perf_engine *p,bool plus,bool minus){
 if(plus&&minus){if(!p->vol_chord){p->vol_chord=true;p->vol_hold=p->frames;}if((uint32_t)(p->frames-p->vol_hold)>=AMEN_SR*4u)p->update_request=true;}else p->vol_chord=false;
}
void perf_fader(perf_engine *p,unsigned k,uint16_t v){if(k>=3||p->macro[k]==v)return;p->macro[k]=v;if(p->rec_state==P_RECORDING||p->rec_state==P_CLOSING)p->rec_touched|=(uint8_t)(1u<<k);if(p->rec_state==P_REPLAY)p->rec_override|=(uint8_t)(1u<<k);}
static int16_t pcm(perf_voice *v,uint32_t i){
 if(i>=v->sample.frames)return 0;
 uint32_t b=i/EXS_BLOCK_FRAMES;amen_cache *c=&v->cache[b&1u];
 if(!c->valid||c->block!=b){size_t off=(size_t)b*EXS_BLOCK_BYTES;c->valid=false;if(off>v->sample.bytes||v->sample.bytes-off<EXS_BLOCK_BYTES||!exs_decode_block(v->sample.data+off,EXS_BLOCK_BYTES,c->pcm,EXS_BLOCK_FRAMES))return 0;c->block=b;c->valid=true;}
 return c->pcm[i%EXS_BLOCK_FRAMES];
}
static int32_t grain_read(perf_voice *v,uint64_t pos){
 uint32_t i=(uint32_t)(pos>>16);
 if(i>=v->end)i=v->end-1u;
 uint32_t fr=(uint32_t)pos&65535u;
 int32_t a=pcm(v,i),b=pcm(v,i+1u<v->end?i+1u:i);
 return a+(int32_t)(((int64_t)(b-a)*fr)>>16);
}
static int32_t voice_frame(perf_voice *v){
 if(!v->active)return 0;
 /* Short overlapping grains decouple source progress from playback pitch.
    Direct continuous playback remains the default at original tempo/pitch. */
 if(v->stretch){
  unsigned hop=v->stretch_age&255u;
  if(!hop&&v->stretch_age){v->grain[0]=v->grain[1];v->grain[1]=v->grain_target;}
  int32_t a=grain_read(v,v->grain[0]),b=grain_read(v,v->grain[1]);
  int32_t y=(a*(int32_t)(256u-hop)+b*(int32_t)hop)/256;
  v->grain[0]+=v->increment;v->grain[1]+=v->increment;v->grain_target+=v->stretch_rate;
  unsigned g=v->age<PERF_XFADE?v->age:PERF_XFADE;
  uint32_t remain=v->stretch_length-v->stretch_age;if(remain<g)g=remain;
  if(++v->stretch_age>=v->stretch_length)v->active=false;
  v->age++;return y*(int32_t)g/(int32_t)PERF_XFADE;
 }
 uint32_t i=(uint32_t)(v->pos>>16),fr=(uint32_t)v->pos&65535u;
 int32_t a=pcm(v,i),b=pcm(v,i+1u<v->end?i+1u:i);
 int32_t y=a+(int32_t)(((int64_t)(b-a)*fr)>>16);
 uint64_t distance=v->reverse?v->pos-((uint64_t)v->begin<<16):((uint64_t)v->end<<16)-v->pos;
 uint32_t remain=(uint32_t)(distance/v->increment);
 unsigned g=v->age<PERF_XFADE?v->age:PERF_XFADE;if(remain<g)g=remain;
 y=y*(int32_t)g/(int32_t)PERF_XFADE;v->age++;
 if(v->reverse){if(distance<v->increment)v->active=false;else v->pos-=v->increment;}
 else{v->pos+=v->increment;if(v->pos>=((uint64_t)v->end<<16))v->active=false;}
 return y;
}
static void trigger(perf_engine *p,perf_event e,bool consecutive){
 const perf_sample *s=&p->bank[e.sample];unsigned n=s->beats*4u,slice=e.slice%n;
 uint32_t begin=(uint32_t)((uint64_t)s->pcm.frames*slice/n),end=(uint32_t)((uint64_t)s->pcm.frames*(slice+1u)/n);
 uint32_t duration=p->external?p->clock_interval*6u:(uint32_t)((uint64_t)AMEN_SR*60u/(4u*p->bpm));
 if(duration<256u)duration=256u;
 bool nominal=duration>=4210u&&duration<=4260u;
 bool forward=e.flags==0&&e.roll==1&&e.pitch==0&&nominal;
 perf_voice *old=&p->voice[p->active_voice];
 /* Do not retrigger contiguous audio at the 16th-note boundary.
    At the nominal tempo, a 64-source-frame tolerance covers integer phase rounding.
    A genuine jump or external tempo mismatch still crossfades. */
 if(consecutive&&forward&&old->active&&!old->reverse&&old->sample.data==s->pcm.data&&old->end==s->pcm.frames){
  uint32_t pos=(uint32_t)(old->pos>>16);
  uint32_t diff=pos>begin?pos-begin:begin-pos;
  if(diff<=64u)return;
 }
 p->active_voice^=1u;perf_voice *v=&p->voice[p->active_voice];memset(v,0,sizeof(*v));p->fade=PERF_XFADE;
 if(e.flags&P_SILENCE)return;
 v->sample=s->pcm;v->begin=begin;v->end=forward?s->pcm.frames:end;
 v->reverse=(e.flags&P_REVERSE)!=0;v->pos=(uint64_t)(v->reverse?v->end-1u:v->begin)<<16;
 v->increment=(uint32_t)((uint64_t)semitone[(unsigned)(e.pitch+12)]*AMEN_SRC_SR/AMEN_SR);v->active=true;
 if(!forward&&e.flags==0&&e.roll==1){v->stretch=true;v->stretch_length=duration;v->stretch_rate=(uint32_t)(((uint64_t)(end-begin)<<16)/duration);v->grain[0]=v->grain[1]=v->grain_target=(uint64_t)begin<<16;}
}
static perf_event choose(perf_engine *p,unsigned step){
 if(p->sample!=p->selected){p->manual_left=0;p->manual_cursor=0;p->manual_origin=0;}
 p->sample=p->selected;p->pitch=p->pitch_request;
 unsigned n=p->bank[p->sample].beats*4u,slot=step&15u,base=(step-slot)%n;
 perf_event e={p->sample,(uint8_t)(step%n),1,0,p->pitch};
 int pad=p->pad_pending;p->pad_pending=-1;
 /* The colored keys are cue points distributed across the full loop, not repeats. */
 if(pad>=0){p->manual_origin=(uint8_t)((unsigned)pad*n/16u);p->manual_cursor=p->manual_origin;p->manual_left=PERF_CUE_MIN_STEPS;}
 bool manual=p->manual_left>0||p->pads!=0;
 if(manual){e.slice=(uint8_t)(p->manual_cursor%n);unsigned rel=(e.slice+n-p->manual_origin)%n;p->manual_cursor=(uint8_t)((p->manual_origin+(rel+1u)%PERF_CUE_MIN_STEPS)%n);if(p->manual_left)p->manual_left--;}
 if(!manual&&slot&&chance(p,p->macro[0])){static const uint8_t rhythm[]={0,2,4,6,8,10,12,14,3,7,11,15};e.slice=(uint8_t)((base+rhythm[rng(p)%12u])%n);}
 /* BREAK is varied rhythmic/timbral manipulation: never generates reverse or silence.
    Pitch values are per-event offsets, never alter the user's OCT setting. */
 if(!manual&&slot&&chance(p,p->macro[1])){
  unsigned mode=rng(p)%6u;
  if(mode==0)e.roll=2;
  else if(mode==1)e.slice=(uint8_t)((base+(slot&~1u))%n);
  else if(mode==2)e.slice=(uint8_t)((base+((slot+4u)&15u))%n);
  else if(mode==3)e.slice=(uint8_t)((base+(slot&~3u))%n);
  else{static const int8_t offsets[]={-7,-5,-3,3,5,7};int pt=(int)e.pitch+offsets[rng(p)%6u];e.pitch=(int8_t)(pt<-12?-12:pt>12?12:pt);}
 }
 /* Macro 3 is exclusively a rhythmic gate, with longer drops as it rises.
    Last sixteenth becomes most likely first; then the rest of the final beat.
    Never introduce a reverse, slice jump or retrigger from this macro. */
 if(!manual&&slot>=12){
  uint32_t density=(uint32_t)p->macro[2]*4u;
  uint32_t threshold=(15u-slot)*65535u;
  if(density>threshold){
   uint32_t probability=density-threshold;
   if(probability>=65535u||chance(p,(uint16_t)probability)){e.flags|=P_SILENCE;e.roll=1;}
  }
 }

 if(key(p,P_FREEZE)&&p->started)e.slice=(uint8_t)(p->current.slice%n);
 if(key(p,P_REV))e.flags|=P_REVERSE;
 /* Upper black keys: the A5 subdivision was relative to a whole
    1/16 of the sample, a full beat on Amen, not an A8 sixteenth.
    Use at least a beat for all five samples, then repeat 1/2 or 1/4
    of that phrase. Lower keys keep A8 short roll/fill. */
 if(key(p,P_LEGACY_ROLL)||key(p,P_LEGACY_FILL)){
  unsigned span=n/16u;if(span<4u)span=4u;
  unsigned part=span/(key(p,P_LEGACY_FILL)?4u:2u);if(!part)part=1;
  unsigned position=manual?(e.slice+n-p->manual_origin)%n:step%span;
  unsigned origin=manual?p->manual_origin:step-step%span;
  e.slice=(uint8_t)((origin+position%part)%n);e.roll=1;
 }
 /* Lower ROLL/FILL: A8 behavior, FILL wins. */
 if(key(p,P_ROLL))e.roll=2;
 if(key(p,P_FILL))e.roll=4;
 if(key(p,P_DROP))e.flags|=P_SILENCE;
 if(e.flags&P_SILENCE){e.flags=P_SILENCE;e.roll=1;}
 return e;
}
static void step(perf_engine *p){
 perf_event previous=p->current;
 unsigned index=p->next_step++;bool bar=(index&15u)==0;
 if(bar&&p->rec_state==P_ARMED){p->rec_state=P_RECORDING;p->rec_count=0;p->rec_touched=0;}
 if((p->rec_state==P_CLOSING&&bar&&p->rec_count)||((p->rec_state==P_RECORDING||p->rec_state==P_CLOSING)&&p->rec_count==PERF_RECORD_STEPS)){
  p->record_length=p->rec_count;p->rec_pos=0;p->rec_override=0;p->rec_state=P_REPLAY;
 }
 /* Capture the inputs at the exact same clock boundary at which they affect sound.
    Short taps are latched until this boundary. Random choices remain unrecorded. */
 perf_motion live={.pads=p->pads,.fx=(p->down|p->fx_pending)&fx_mask(),.cue=p->pad_pending,.macro_mask=p->rec_touched};
 memcpy(live.macro,p->macro,sizeof live.macro);
 if((p->rec_state==P_RECORDING||p->rec_state==P_CLOSING)&&p->rec_count<PERF_RECORD_STEPS)p->recorded[p->rec_count++]=live;
 uint32_t physical_down=p->down;
 p->down=(physical_down&~fx_mask())|live.fx;
 if(p->rec_state==P_REPLAY&&p->record_length){
  if(p->rec_pos==0)p->rec_override=0;
  const perf_motion *m=&p->recorded[p->rec_pos];
  p->rec_pos=(p->rec_pos+1)%p->record_length;
  /* Live colored keys have priority; live black effects combine with the loop.
     Fader motion temporarily takes priority until the next automation cycle. */
  if(!live.pads&&live.cue<0){p->pads=m->pads;p->pad_pending=m->cue;}
  p->down|=m->fx;
  for(unsigned k=0;k<3;k++)if((m->macro_mask&(1u<<k))&&!(p->rec_override&(1u<<k)))p->macro[k]=m->macro[k];
 }
 p->current=choose(p,index);
 p->pads=live.pads;p->down=physical_down;p->pad_pending=-1;p->fx_pending=0;
 memcpy(p->macro,live.macro,sizeof p->macro);
 bool consecutive=p->started&&previous.sample==p->current.sample&&previous.roll==1&&previous.flags==0&&previous.pitch==0&&p->current.slice==(unsigned)previous.slice+1u;
 trigger(p,p->current,consecutive);p->steps++;p->started=true;
}
static void tick(perf_engine *p){
 p->clock_count++;
 if(p->clock_seen){
  uint32_t dt=p->frames-p->last_clock_frame;
  if(dt>=AMEN_SR/240u&&dt<=AMEN_SR/8u)p->clock_interval=dt;
 }
 p->last_clock_frame=p->frames;p->clock_seen=true;
 if(!p->playing){p->roll_pending=false;return;}
 if(p->subtick==0){p->roll_pending=false;step(p);}
 else if(p->current.roll==4){
  /* Four equal subdivisions of six MIDI clocks: 0, 1.5, 3, 4.5.
     Half-clock interpolation avoids an accidental 6x stutter. */
  if(p->subtick==3){p->roll_pending=false;trigger(p,p->current,false);}
  else if(p->subtick==1||p->subtick==4){p->roll_due=p->frames+p->clock_interval/2u;p->roll_pending=true;}
 }else if(p->current.roll>1&&p->subtick%(6u/p->current.roll)==0)trigger(p,p->current,false);
 p->subtick=(p->subtick+1)%6u;
}
void perf_midi_in(perf_engine *p,uint8_t port,uint8_t b){
 if((port!=P_MIDI_TRS&&port!=P_MIDI_USB)||(b!=0xf8&&b!=0xfa&&b!=0xfb&&b!=0xfc))return;
 if(p->external&&p->external!=port)return;
 if(!p->external){p->external=port;p->subtick=0;}
 p->last_rx=p->frames;p->rx_valid=true;emit(p,b,(uint8_t)(P_MIDI_BOTH&~port));
 if(b==0xfa){start(p);p->phase=0;}
 else if(b==0xfb)p->playing=true;
 else if(b==0xfc)stop(p);
 else tick(p);
}
void perf_render(perf_engine *p,int16_t *out,size_t count){
 for(size_t i=0;i<count;i++){
  if(key(p,P_REC)&&!p->rec_long&&(uint32_t)(p->frames-p->rec_pressed_at)>=AMEN_SR*3u/2u){rec_clear(p);p->rec_long=true;}
  if(p->bpm_repeat&&(int32_t)(p->frames-p->bpm_due)>=0){bpm_adjust(p,p->bpm_delta);p->bpm_due=p->frames+(p->bpm_repeated?AMEN_SR/12u:AMEN_SR*2u/5u);p->bpm_repeated=true;}
  if(p->pitch_pending&&(int32_t)(p->frames-p->pitch_due)>=0){int pitch=p->pitch_request+p->pitch_delta;p->pitch_request=(int8_t)(pitch<-12?-12:pitch>12?12:pitch);p->pitch_pending=false;}
  if(p->external&&p->rx_valid&&(uint32_t)(p->frames-p->last_rx)>=AMEN_SR){if(p->playing)stop(p);p->external=0;p->phase=0;}
  if(!p->external){if(p->phase>=PERF_CLOCK_DEN){p->phase-=PERF_CLOCK_DEN;emit(p,0xf8,P_MIDI_BOTH);tick(p);}p->phase+=(uint32_t)p->bpm*24u;}
  if(p->playing&&p->roll_pending&&(int32_t)(p->frames-p->roll_due)>=0){p->roll_pending=false;trigger(p,p->current,false);}
  int32_t a=voice_frame(&p->voice[p->active_voice]),b=0;
  if(p->fade){b=voice_frame(&p->voice[1-p->active_voice]);a=(a*(int32_t)(PERF_XFADE-p->fade)+b*(int32_t)p->fade)/(int32_t)PERF_XFADE;p->fade--;}
  int32_t target=gains[p->volume],d=target-p->gain;p->gain+=d>128?128:d< -128?-128:d;
  out[i]=(int16_t)((a*p->gain)/32767*3/4);p->frames++;
 }
}
