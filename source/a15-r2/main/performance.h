#ifndef EXS_PERFORMANCE_H
#define EXS_PERFORMANCE_H
#include "amen.h"
#include <stdbool.h>
#include <stdint.h>
#define PERF_SAMPLES 5u
#define PERF_PADS 14u
#define PERF_RECORD_STEPS 64u
#define PERF_CLOCK_DEN (AMEN_SR*60u)
#define PERF_XFADE 144u
#define PERF_FILL_DECLICK 96u
#define PERF_CUE_MIN_STEPS 4u
enum {P_REV,P_LEGACY_ROLL,P_LEGACY_FILL,P_FREEZE,P_REC,P_PLAY,P_DROP,P_ROLL,P_FILL,P_SHIFT};
enum {P_STOPPED,P_ARMED,P_RECORDING,P_CLOSING,P_REPLAY};
enum {P_MIDI_TRS=1,P_MIDI_USB=2,P_MIDI_BOTH=3};
enum {P_REVERSE=1,P_SILENCE=2};
typedef struct {amen_sample pcm;uint8_t beats;} perf_sample;
typedef struct {uint8_t sample,slice,roll,flags;int8_t pitch;} perf_event;
/* One quantized input frame, never a rendered pattern or audio. */
typedef struct {uint32_t pads,fx;int8_t cue;uint8_t sample,sample_event,pad_count,pad_order[PERF_PADS];} perf_motion;
typedef struct {amen_sample sample;amen_cache cache[4];uint8_t cache_next;uint32_t decode_count;uint64_t pos;uint32_t begin,end,increment,age;bool active,reverse;bool sustain;uint8_t velocity;} perf_voice;
typedef void (*perf_tx)(void *,uint8_t,uint8_t);
typedef struct {
 perf_sample bank[PERF_SAMPLES];perf_voice voice[2];perf_event current;perf_motion recorded[PERF_RECORD_STEPS];
 perf_tx send;void *send_ctx;
 uint32_t phase,frames,steps,random,last_rx,down,pads,vol_hold,pitch_due;
 uint16_t macro[3];int32_t gain;
 uint8_t sample,selected,subtick,volume,external,rec_state,rec_count,rec_pos,record_length;
 int8_t pitch,pitch_request,pad_pending,last_pad,pitch_delta,arp_pad;uint8_t arp_phase,pad_count,pad_order[PERF_PADS],arp_prev_count,arp_prev_order[PERF_PADS];uint8_t functions,manual_cursor,manual_left,manual_origin,oct_mode;uint16_t bpm,clock_bpm;int8_t bpm_delta;uint32_t bpm_due;bool bpm_repeat,bpm_repeated,oct_block;
 bool playing,update_request,vol_chord,pitch_chord,pitch_pending,started,rx_valid;
 uint32_t next_step;unsigned fade,active_voice;uint32_t clock_count;
 uint32_t roll_due,last_clock_frame,clock_interval;bool roll_pending,clock_seen;
 uint32_t fx_pending,rec_pressed_at;bool fill_active,fill_declick_pending,resting;unsigned fill_declick_left;int32_t last_mix,fill_declick_offset;bool rec_long,rec_overdub,rec_sample_pending,rec_sample_override;uint8_t replay_sample;
} perf_engine;
bool perf_init(perf_engine *p,const perf_sample bank[PERF_SAMPLES],perf_tx send,void *ctx);
void perf_black(perf_engine *p,unsigned k,bool down);
void perf_pad(perf_engine *p,unsigned k,bool down);
void perf_pad_velocity(perf_engine *p,unsigned k,bool down,uint8_t velocity);
void perf_functions(perf_engine *p,uint8_t mask);
void perf_volume(perf_engine *p,int delta);
void perf_volume_keys(perf_engine *p,bool plus,bool minus);
void perf_fader(perf_engine *p,unsigned k,uint16_t v);
void perf_midi_in(perf_engine *p,uint8_t port,uint8_t byte);
void perf_render(perf_engine *p,int16_t *out,size_t count);
#endif
