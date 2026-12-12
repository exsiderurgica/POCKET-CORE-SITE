#include "jack_route.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 jack_route j;
 jack_init(&j,0);
 assert(jack_tick(&j,1,0)==JACK_NONE);
 assert(jack_tick(&j,1,99)==JACK_NONE);
 assert(jack_tick(&j,1,100)==JACK_SELECT_46);
 assert(jack_tick(&j,1,599)==JACK_NONE);
 assert(jack_tick(&j,1,600)==JACK_ENABLE_46);
 assert(jack_tick(&j,0,610)==JACK_NONE);
 assert(jack_tick(&j,1,620)==JACK_NONE);
 assert(jack_tick(&j,1,730)==JACK_NONE);
 assert(jack_tick(&j,0,740)==JACK_NONE);
 assert(jack_tick(&j,0,840)==JACK_SELECT_45);
 assert(jack_tick(&j,0,940)==JACK_ENABLE_45);
 assert(jack_tick(&j,1,950)==JACK_NONE);
 assert(jack_tick(&j,1,1050)==JACK_SELECT_46);
 assert(jack_tick(&j,0,1070)==JACK_MUTE);
 assert(jack_tick(&j,0,1170)==JACK_SELECT_45);
 assert(jack_tick(&j,0,1270)==JACK_ENABLE_45);
 assert(jack_tick(&j,1,1280)==JACK_NONE);
 assert(jack_tick(&j,1,1380)==JACK_SELECT_46);
 assert(jack_tick(&j,1,1480)==JACK_ENABLE_46);
 jack_init(&j,UINT32_MAX-50);
 assert(jack_tick(&j,0,UINT32_MAX-50)==JACK_NONE);
 assert(jack_tick(&j,0,49)==JACK_SELECT_45);
 assert(jack_tick(&j,0,549)==JACK_ENABLE_45);
 puts("PASS jack: A8 corrected polarity from A7 hot-plug report, startup, insertion/removal, bounce, aborted switch and timer wrap");
}
