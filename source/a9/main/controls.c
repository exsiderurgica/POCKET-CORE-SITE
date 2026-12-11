#include "controls.h"
#include <string.h>
static const int32_t gain_table[EXS_MASTER_LEVELS]={0,44,58,78,104,138,184,246,328,437,583,777,1036,1382,1843,2457,3277,4370,5827,7770,10362,13818,18426,24572,32767};
static void reset_pickup(exs_controls *c){for(unsigned i=0;i<3;i++){c->pickup[i]=false;c->previous_valid[i]=false;}}
void exs_controls_init(exs_controls *c,amen_engine *e){
 memset(c,0,sizeof(*c));c->engine=e;c->volume=23;c->gain=gain_table[c->volume];
 c->params[EXS_ROOT][0]=(uint16_t)e->break_amount*257u;
 c->params[EXS_ROOT][1]=(uint16_t)e->break_amount*257u;
 c->params[EXS_SAMPLE][1]=32768;
 c->params[EXS_BF22][0]=65535;c->params[EXS_DELAY][1]=22000;c->params[EXS_DELAY][2]=32768;c->params[EXS_REVERB][1]=33000;exs_fx_init(&c->fx);
}
static void save(exs_controls *c){
 amen_engine *e=c->engine;exs_snapshot *s=&c->saved;
 memcpy(s->params,c->params,sizeof(s->params));memcpy(s->pattern,e->pattern,16);
 s->seed=e->seed;s->increment=e->increment;s->bpm=e->bpm;s->roll=e->roll;s->break_amount=e->break_amount;
 s->reverse=e->reverse;s->freeze=e->freeze;s->crush=e->crush;c->saved_valid=true;
}
static void restore(exs_controls *c){
 amen_engine *e=c->engine;const exs_snapshot *s=&c->saved;
 memcpy(c->params,s->params,sizeof(c->params));memcpy(e->pattern,s->pattern,16);
 e->seed=s->seed;e->increment=s->increment;e->bpm=s->bpm;e->roll=s->roll;e->break_amount=s->break_amount;
 e->reverse=s->reverse;e->freeze=s->freeze;e->crush=s->crush;
 /* Preserve clock position, active sample cursor, transport, master and mute. */
 c->saved_valid=false;reset_pickup(c);
}
void exs_black_key(exs_controls *c,unsigned key,bool pressed){
 if(key>EXS_SHIFT)return;
 uint32_t mask=1u<<key;bool old=(c->down&mask)!=0;
 if(pressed==old)return;
 if(pressed)c->down|=mask;else c->down&=~mask;
 amen_engine *e=c->engine;
 if(key==EXS_SHIFT)return;
 /* Momentary performance switches. */
 if(key==EXS_REV){e->reverse=pressed;return;}
 if(key==EXS_FREEZE){e->freeze=pressed;return;}
 if(key==EXS_ROLL||key==EXS_FILL){e->roll=(c->down&(1u<<EXS_FILL))?4:(c->down&(1u<<EXS_ROLL))?2:1;return;}
 if(!pressed)return;
 switch(key){
  case EXS_SNAPSHOT:if(!c->recall_stage){if(!c->saved_valid)save(c);else{c->recall_stage=1;c->recall_frames=EXS_RECALL_RAMP;}}break;
  case EXS_PLAY:e->playing=!e->playing;break;
  case EXS_MUTE:c->muted=!c->muted;break;
  case EXS_REGEN:amen_regenerate(e,e->break_amount);break;
  case EXS_RESET:e->phase=e->period;e->step=15;e->active=false;break;
  default:break;
 }
}
void exs_colored_key(exs_controls *c,unsigned octave,unsigned index,bool pressed){
 if(octave>1||index>6||!pressed)return;
 /* octave 0 = upper, 1 = lower. SHIFT + lower C/D = slices 15/16. */
 unsigned slice=(octave==0?7:0)+index;
 if(octave==1&&index<2&&(c->down&(1u<<EXS_SHIFT)))slice=14+index;
 amen_trigger_slice(c->engine,slice);
}
void exs_page_key(exs_controls *c,unsigned page){
 if(page==EXS_ROOT||page>=EXS_PAGES)return;
 c->page=c->page==page?EXS_ROOT:page;reset_pickup(c);
}
bool exs_fader(exs_controls *c,unsigned fader,uint16_t value){
 if(fader>=3)return false;
 uint16_t target=c->params[c->page][fader];
 if(!c->pickup[fader]){
  int delta=(int)value-(int)target;
  bool cross=c->previous_valid[fader]&&((c->previous[fader]<=target&&value>=target)||(c->previous[fader]>=target&&value<=target));
  c->previous[fader]=value;c->previous_valid[fader]=true;
  if(!cross&&(delta>768||delta< -768))return false;
  c->pickup[fader]=true;
 }
 c->params[c->page][fader]=value;
 /* Only existing A1 DSP is activated. Others store values for later integration. */
 if(c->page==EXS_ROOT&&fader==0)amen_regenerate(c->engine,(uint8_t)(value>>8));
 if(c->page==EXS_ROOT&&fader==1)c->engine->break_amount=(uint8_t)(value>>8);
 if(c->page==EXS_SAMPLE&&fader==1){unsigned ratio=value<=32768?16384u+(unsigned)value*3u/2u:65536u+((unsigned)value-32768u)*6u;amen_pitch(c->engine,ratio);}
 return true;
}
void exs_volume(exs_controls *c,int direction){
 if(direction>0&&c->volume<EXS_MASTER_LEVELS-1)c->volume++;
 if(direction<0&&c->volume>0)c->volume--;
}
void exs_controls_render(exs_controls *c,int16_t *dst,size_t frames){
 for(size_t i=0;i<frames;i++){
  int16_t raw;amen_render(c->engine,&raw,1);
  int32_t target=c->muted?0:gain_table[c->volume],d=target-c->gain;
  c->gain+=d>128?128:d< -128?-128:d;
  uint32_t fade=EXS_RECALL_RAMP;
  if(c->recall_stage==1){fade=c->recall_frames;if(--c->recall_frames==0){restore(c);c->recall_stage=2;c->recall_frames=EXS_RECALL_RAMP;}}
  else if(c->recall_stage==2){fade=EXS_RECALL_RAMP-c->recall_frames;if(--c->recall_frames==0)c->recall_stage=0;}
  raw=exs_fx_tick(&c->fx,(int16_t)((int32_t)raw*(int32_t)fade/(int32_t)EXS_RECALL_RAMP),c->params[EXS_BF22],c->params[EXS_DELAY],c->params[EXS_REVERB]);
  dst[i]=(int16_t)(((int32_t)raw*c->gain)/32767);
 }
}
