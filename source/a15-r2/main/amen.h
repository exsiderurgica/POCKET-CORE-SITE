#ifndef EXS_AMEN_H
#define EXS_AMEN_H
#include "exs_adpcm.h"
#include <stdbool.h>
#include <stdint.h>
#define AMEN_SR 48000u
#define AMEN_SRC_SR 32000u
#define AMEN_SLICES 16u
#define AMEN_FADE 96u
typedef struct { const uint8_t *data; size_t bytes; uint32_t frames; } amen_sample;
typedef struct { uint32_t block; int16_t pcm[EXS_BLOCK_FRAMES]; bool valid; } amen_cache;
typedef struct { amen_sample sample; amen_cache cache[2]; uint32_t seed, phase, steps, age, begin, end, period, source_rate; uint64_t position; uint32_t increment; uint16_t bpm; uint8_t pattern[16], step, roll, held_slice, break_amount; bool reverse, freeze, playing, active, crush; uint8_t crush_phase; int16_t held; } amen_engine;
bool amen_init(amen_engine *e, amen_sample sample, uint32_t seed);
void amen_regenerate(amen_engine *e, uint8_t amount);
void amen_tempo(amen_engine *e,unsigned bpm);
void amen_pitch(amen_engine *e, unsigned ratio_q16);
bool amen_set_sample(amen_engine *e, amen_sample sample, unsigned rate, unsigned beats);
void amen_trigger_slice(amen_engine *e, unsigned slice);
void amen_render(amen_engine *e,int16_t *dst,size_t frames);
#endif
