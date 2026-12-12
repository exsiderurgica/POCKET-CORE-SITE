#include "exs_adpcm.h"
static const int steps[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int adjust[8]={-1,-1,-1,-1,2,4,6,8};
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
size_t exs_decode_block(const uint8_t *in,size_t bytes,int16_t *out,size_t frames){
 if(!in||!out||bytes<256||frames<505||in[2]>88||in[3])return 0;
 int p=(int)in[0]+256*(int)in[1];if(p>=32768)p-=65536;int idx=in[2];out[0]=(int16_t)p;
 for(size_t n=0;n<504;n++){
  unsigned code=(in[4+n/2]>>((n&1)*4))&15;int s=steps[idx];int d=(s>>3)+((code&1)?s>>2:0)+((code&2)?s>>1:0)+((code&4)?s:0);
  p=clamp(p+((code&8)?-d:d),-32768,32767);idx=clamp(idx+adjust[code&7],0,88);out[n+1]=(int16_t)p;
 }
 return 505;
}
