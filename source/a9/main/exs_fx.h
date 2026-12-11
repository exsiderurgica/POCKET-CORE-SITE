#pragma once
#include <stdint.h>
#define EXS_DELAY_N 24000
#define EXS_REV_A 1557
#define EXS_REV_B 2137
typedef struct {
 int16_t delay[EXS_DELAY_N], rev_a[EXS_REV_A],rev_b[EXS_REV_B];
 unsigned dp,ra,rb;
 float lp,bp,cut,res,drive,dm,df,dt,rm,rf,rd,da,db;
} exs_fx;
void exs_fx_init(exs_fx *f);
int16_t exs_fx_tick(exs_fx *f,int16_t in,const uint16_t filter[3],const uint16_t delay[3],const uint16_t reverb[3]);
