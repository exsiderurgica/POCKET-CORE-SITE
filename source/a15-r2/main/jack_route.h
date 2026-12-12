#pragma once
#include <stdint.h>
#include <stdbool.h>
/* A7 physical test: speaker plays only with jack inserted; outputs inverted. Restore opposite route, same break-before-make state machine. Physical verification still required. */
typedef struct {int8_t candidate,active,pending;uint32_t changed,settle;} jack_route;
enum {JACK_NONE=0,JACK_MUTE=1,JACK_SELECT_45=2,JACK_SELECT_46=3,JACK_ENABLE_45=4,JACK_ENABLE_46=5};
static inline void jack_init(jack_route *j,uint32_t now){*j=(jack_route){.candidate=-1,.active=-1,.pending=-1,.changed=now,.settle=500};}
static inline int jack_tick(jack_route *j,bool raw,uint32_t now){
 int8_t route=raw?0:1;
 if(route!=j->candidate){
  j->candidate=route;j->changed=now;
  if(j->pending>=0){j->pending=-1;j->active=-1;return JACK_MUTE;}
  return JACK_NONE;
 }
 if(j->pending>=0){
  if((uint32_t)(now-j->changed)<j->settle)return JACK_NONE;
  j->active=j->pending;j->pending=-1;j->settle=100;
  return j->active?JACK_ENABLE_45:JACK_ENABLE_46;
 }
 if(route==j->active||(uint32_t)(now-j->changed)<100)return JACK_NONE;
 j->pending=route;j->active=-1;j->changed=now;
 return route?JACK_SELECT_45:JACK_SELECT_46;
}
