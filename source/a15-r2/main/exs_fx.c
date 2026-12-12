#include "exs_fx.h"
#include <string.h>
static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
static float unit(uint16_t x){return x*(1.f/65535.f);}
static float smooth(float x,float y){return x+(y-x)*(1.f/128.f);}
static int16_t pcm(float x){return (int16_t)(clamp(x,-0.999f,0.999f)*32767.f);}
void exs_fx_init(exs_fx *f){memset(f,0,sizeof(*f));f->cut=1.f;f->dt=12000.f;f->rd=.5f;}
/* Original EXS provisional low-pass, feedback delay and parallel comb reverb.
   Not a circuit-accurate BF22 or a port of Tracker/Ectocore DSP. */
int16_t exs_fx_tick(exs_fx *f,int16_t in,const uint16_t fi[3],const uint16_t de[3],const uint16_t re[3]){
 float x=in*(1.f/32768.f);
 f->cut=smooth(f->cut,unit(fi[0]));f->res=smooth(f->res,unit(fi[1]));f->drive=smooth(f->drive,unit(fi[2]));
 float k=.004f+.36f*f->cut*f->cut;
 float high=x-f->lp-(1.4f-.85f*f->res)*f->bp;
 f->bp=clamp(f->bp+k*high,-2.f,2.f);f->lp=clamp(f->lp+k*f->bp,-2.f,2.f);
 float mix=clamp((1.f-f->cut)*20.f,0.f,1.f);
 x=x+(f->lp-x)*mix;
 if(f->drive>.001f){float y=x*(1.f+5.f*f->drive);x=y/(1.f+(y<0?-y:y)*f->drive);}
 f->dm=smooth(f->dm,unit(de[0]));f->df=smooth(f->df,.84f*unit(de[1]));f->dt=smooth(f->dt,960.f+(EXS_DELAY_N-961.f)*unit(de[2]));
 unsigned d=(unsigned)clamp(f->dt,1.f,EXS_DELAY_N-1.f);
 float wet=f->delay[(f->dp+EXS_DELAY_N-d)%EXS_DELAY_N]*(1.f/32768.f);
 f->delay[f->dp]=pcm(x+wet*f->df);if(++f->dp==EXS_DELAY_N)f->dp=0;
 x=x*(1.f-f->dm)+wet*f->dm;
 f->rm=smooth(f->rm,unit(re[0]));f->rf=smooth(f->rf,.15f+.72f*unit(re[1]));f->rd=smooth(f->rd,.1f+.85f*unit(re[2]));
 float a=f->rev_a[f->ra]*(1.f/32768.f),b=f->rev_b[f->rb]*(1.f/32768.f);
 f->da+=f->rd*(a-f->da);f->db+=f->rd*(b-f->db);
 f->rev_a[f->ra]=pcm(x*.5f+f->da*f->rf);f->rev_b[f->rb]=pcm(x*.5f+f->db*f->rf);
 if(++f->ra==EXS_REV_A)f->ra=0;
 if(++f->rb==EXS_REV_B)f->rb=0;
 return pcm(x*(1.f-f->rm)+(a+b)*.5f*f->rm);
}
