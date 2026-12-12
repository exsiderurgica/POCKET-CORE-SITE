#include "amen.h"
#include <string.h>
#define PERIOD (AMEN_SR*60u)
#define ONE 65536u
static uint32_t rng(amen_engine *e){uint32_t x=e->seed;x^=x<<13;x^=x>>17;x^=x<<5;return e->seed=x;}
void amen_tempo(amen_engine *e,unsigned bpm){e->bpm=bpm<30?30:bpm>300?300:bpm;}
void amen_pitch(amen_engine *e,unsigned r){if(r<ONE/4)r=ONE/4;if(r>ONE*4)r=ONE*4;e->increment=(uint32_t)((uint64_t)r*e->source_rate/AMEN_SR);}
bool amen_init(amen_engine *e,amen_sample s,uint32_t seed){if(!e||!s.data||s.frames<16||s.bytes%EXS_BLOCK_BYTES||((uint64_t)s.frames+EXS_BLOCK_FRAMES-1)/EXS_BLOCK_FRAMES!=s.bytes/EXS_BLOCK_BYTES)return false;memset(e,0,sizeof(*e));e->sample=s;e->seed=seed?seed:1;e->playing=true;e->source_rate=AMEN_SRC_SR;e->period=PERIOD;e->phase=PERIOD;e->step=15;e->roll=1;amen_tempo(e,170);amen_pitch(e,ONE);amen_regenerate(e,0);return true;}
void amen_regenerate(amen_engine *e,uint8_t amount){e->break_amount=amount;for(unsigned i=0;i<16;i++)e->pattern[i]=(i!=0&&(rng(e)&255u)<amount)?(uint8_t)(rng(e)&15u):(uint8_t)i;}
bool amen_set_sample(amen_engine *e,amen_sample s,unsigned rate,unsigned beats){
 if(!e||!s.data||s.frames<16||s.bytes%EXS_BLOCK_BYTES||((uint64_t)s.frames+EXS_BLOCK_FRAMES-1)/EXS_BLOCK_FRAMES!=s.bytes/EXS_BLOCK_BYTES||rate<8000||rate>48000||!beats||beats>128)return false;
 unsigned ratio=(unsigned)(((uint64_t)e->increment*AMEN_SR+e->source_rate/2)/e->source_rate);
 e->sample=s;e->source_rate=rate;e->period=(uint32_t)((uint64_t)AMEN_SR*60u*beats/4u);e->phase=e->period;e->step=15;e->active=false;e->held_slice=0;e->cache[0].valid=e->cache[1].valid=false;
 amen_pitch(e,ratio);return true;
}
static int16_t read_sample(amen_engine *e,uint32_t i){if(i>=e->sample.frames)return 0;uint32_t b=i/EXS_BLOCK_FRAMES;amen_cache *c=&e->cache[b&1];if(!c->valid||c->block!=b){size_t off=(size_t)b*EXS_BLOCK_BYTES;c->valid=false;if(off>e->sample.bytes||e->sample.bytes-off<EXS_BLOCK_BYTES||!exs_decode_block(e->sample.data+off,EXS_BLOCK_BYTES,c->pcm,EXS_BLOCK_FRAMES))return 0;c->block=b;c->valid=true;}return c->pcm[i%EXS_BLOCK_FRAMES];}
static void trigger(amen_engine *e,uint8_t slice){e->held_slice=slice;e->begin=(uint32_t)((uint64_t)e->sample.frames*slice/16u);e->end=(uint32_t)((uint64_t)e->sample.frames*(slice+1u)/16u);e->position=(uint64_t)(e->reverse?e->end-1u:e->begin)<<16;e->active=true;e->age=0;}
void amen_trigger_slice(amen_engine *e,unsigned slice){if(slice<16)trigger(e,(uint8_t)slice);}
static int16_t frame(amen_engine *e){if(!e->playing)return 0;if(e->phase>=e->period){e->phase-=e->period;e->step=(e->step+1u)&15u;e->steps++;trigger(e,e->freeze?e->held_slice:e->pattern[e->step]);}else if(e->roll>1){unsigned n=e->roll>8?8:e->roll;uint32_t inc=4u*e->bpm;uint32_t old=e->phase>=inc?e->phase-inc:0;if((uint64_t)e->phase*n/e->period!=(uint64_t)old*n/e->period)trigger(e,e->held_slice);}
int32_t v=0;if(e->active){uint32_t i=(uint32_t)(e->position>>16);uint32_t f=(uint32_t)e->position&65535u;int32_t a=read_sample(e,i),b=read_sample(e,i+1u<e->end?i+1u:i);v=a+(int32_t)(((int64_t)(b-a)*f)>>16);uint64_t distance=e->reverse?e->position-((uint64_t)e->begin<<16):((uint64_t)e->end<<16)-e->position;uint64_t rem=distance/e->increment;unsigned gain=e->age<AMEN_FADE?e->age:AMEN_FADE;if(rem<gain)gain=(unsigned)rem;uint32_t to_step=(e->period-e->phase)/(4u*e->bpm);if(to_step<gain)gain=to_step;if(e->roll>1){unsigned n=e->roll>8?8:e->roll;uint32_t slot=(uint32_t)((uint64_t)e->phase*n/e->period);uint32_t next=(uint32_t)(((uint64_t)(slot+1)*e->period+n-1)/n);uint32_t to_roll=(next-e->phase)/(4u*e->bpm);if(to_roll<gain)gain=to_roll;}v=v*(int32_t)gain/(int32_t)AMEN_FADE;e->age++;if(e->reverse){if(distance<e->increment)e->active=false;else e->position-=e->increment;}else{e->position+=e->increment;if(e->position>=((uint64_t)e->end<<16))e->active=false;}}
e->phase+=4u*e->bpm;
if(e->crush){/* adapted from _core bitcrush.h; see ATTRIBUTION.txt */if((e->crush_phase++&3u)==0){int32_t q=v>=0?v/256:-(((-v)+255)/256);e->held=(int16_t)(q*256);}v=e->held;}
return (int16_t)(v*3/4);}
void amen_render(amen_engine *e,int16_t *dst,size_t frames){for(size_t i=0;i<frames;i++)dst[i]=frame(e);}
