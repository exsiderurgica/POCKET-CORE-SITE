#ifndef EXS_CONTROLS_H
#define EXS_CONTROLS_H
#include "amen.h"
#include "exs_fx.h"
enum exs_page { EXS_ROOT,EXS_SAMPLE,EXS_BF22,EXS_DELAY,EXS_REVERB,EXS_PAGES };
enum exs_black { EXS_REV,EXS_ROLL,EXS_FILL,EXS_FREEZE,EXS_SNAPSHOT,EXS_PLAY,EXS_MUTE,EXS_REGEN,EXS_RESET,EXS_SHIFT };
#define EXS_MASTER_LEVELS 25
#define EXS_RECALL_RAMP 144u
typedef struct {
 uint16_t params[EXS_PAGES][3];
 uint32_t seed,increment;
 uint16_t bpm;
 uint8_t pattern[16],roll,break_amount;
 bool reverse,freeze,crush;
} exs_snapshot;
typedef struct {
 amen_engine *engine;
 exs_snapshot saved;
 uint16_t params[EXS_PAGES][3],previous[3];
 bool pickup[3],previous_valid[3],saved_valid,muted;
 uint8_t page,volume,recall_stage;
 uint16_t recall_frames;
 uint32_t down;
 int32_t gain;
 exs_fx fx;
} exs_controls;
void exs_controls_init(exs_controls *c,amen_engine *e);
void exs_black_key(exs_controls *c,unsigned key,bool down);
void exs_colored_key(exs_controls *c,unsigned octave,unsigned index,bool down);
void exs_page_key(exs_controls *c,unsigned page);
bool exs_fader(exs_controls *c,unsigned fader,uint16_t value);
void exs_volume(exs_controls *c,int direction);
void exs_controls_render(exs_controls *c,int16_t *dst,size_t frames);
#endif
