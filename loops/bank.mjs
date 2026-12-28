// Pocket-Core A45 compatible block encoder; no bundled samples.
export const RATE=32000, BPM=170, COUNT=10, BLOCK=256, FRAMES=505;
const STEPS=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767];
const ADJ=[-1,-1,-1,-1,2,4,6,8], clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
export function encode(pcm){
 if(!(pcm instanceof Int16Array)||pcm.length<64)throw Error('Invalid PCM');
 const out=new Uint8Array(Math.ceil(pcm.length/FRAMES)*BLOCK), dv=new DataView(out.buffer);
 let idx=0;
 for(let f=0,o=0;f<pcm.length;f+=FRAMES,o+=BLOCK){
  let p=pcm[f]; dv.setInt16(o,p,true);out[o+2]=idx;
  for(let j=0;j<504;j++){
   let delta=pcm[Math.min(f+j+1,pcm.length-1)]-p, code=delta<0?8:0, v=Math.abs(delta),s=STEPS[idx],d=s>>3;
   if(v>=s){code|=4;v-=s;d+=s}
   if(v>=(s>>1)){code|=2;v-=s>>1;d+=s>>1}
   if(v>=(s>>2)){code|=1;d+=s>>2}
   p=clamp(p+((code&8)?-d:d),-32768,32767);idx=clamp(idx+ADJ[code&7],0,88);
   out[o+4+(j>>1)]|=code<<((j&1)*4);
  }
 }
 return out;
}
export function framesFor(beats){if(!Number.isInteger(beats)||beats<1||beats>16)throw Error('Beats must be integer 1–16');return Math.round(beats*60*RATE/BPM)}
export function crc32(bytes){let crc=0xffffffff;for(const b of bytes){crc^=b;for(let i=0;i<8;i++)crc=(crc>>>1)^((crc&1)?0xedb88320:0)}return (crc^0xffffffff)>>>0}
export function makeBank(slots){
 if(slots.length!==COUNT)throw Error('Exactly ten slots required');
 const header=32+COUNT*16, size=header+slots.reduce((s,x)=>s+x.data.length,0);
 const bytes=new Uint8Array(size), v=new DataView(bytes.buffer);
 const u=(o,x)=>v.setUint32(o,x,true);
 bytes.set([80,75,66,49]);u(4,1);u(8,COUNT);u(12,RATE);u(16,BPM);u(20,size);u(24,0);u(28,0);
 let off=header;const rows=[];
 for(let i=0;i<COUNT;i++){
  const {name,beats,frames,data}=slots[i];
  if(frames!==framesFor(beats)||data.length!==Math.ceil(frames/FRAMES)*BLOCK)throw Error('Invalid slot '+(i+1));
  for(let j=0;j<data.length;j+=BLOCK)if(data[j+2]>88||data[j+3]!==0)throw Error('Invalid block header');
  const q=32+i*16;u(q,off);u(q+4,data.length);u(q+8,frames);u(q+12,beats);
  bytes.set(data,off); rows.push({name,beats,frames,offset:off,bytes:data.length});off+=data.length;
 }
 u(24,crc32(bytes.subarray(32)));
 return {bytes,rows};
}

// Validate imported packs independently of the source audio. No I/O.
export function inspectBank(bytes){
 if(!(bytes instanceof Uint8Array)||bytes.length<192||bytes.length>1048576)throw Error('Invalid PKB size');
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),u=o=>v.getUint32(o,true);
 if(u(0)!==0x31424b50||u(4)!==1||u(8)!==COUNT||u(12)!==RATE||u(16)!==BPM||u(20)!==bytes.length||u(28)!==0||u(24)!==crc32(bytes.subarray(32)))throw Error('Invalid PKB header or CRC');
 let next=192;const slots=[];
 for(let i=0;i<COUNT;i++){
  const p=32+i*16,offset=u(p),size=u(p+4),frames=u(p+8),beats=u(p+12);
  if(offset!==next||frames!==framesFor(beats)||size!==Math.ceil(frames/FRAMES)*BLOCK||size>bytes.length-offset)throw Error('Invalid PKB slot '+(i+1));
  for(let j=offset;j<offset+size;j+=BLOCK)if(bytes[j+2]>88||bytes[j+3]!==0)throw Error('Invalid PKB block');
  slots.push({offset,size,frames,beats});next+=size;
 }
 if(next!==bytes.length)throw Error('Trailing PKB data');
 return slots;
}
// Commit descriptor is placed in its own 4 KiB sector only AFTER the inactive
// bank has been written and read back. This prepares bytes; never writes USB.
export function prepareCommit(bytes,generation){
 inspectBank(bytes);
 if(!Number.isInteger(generation)||generation<1||generation>0xffffffff)throw Error('Invalid generation');
 const sector=new Uint8Array(4096).fill(255),v=new DataView(sector.buffer),u=(o,x)=>v.setUint32(o,x,true);
 u(0,0x31434b50);u(4,1);u(8,generation);u(12,bytes.length);u(16,crc32(bytes));u(20,crc32(sector.subarray(0,20)));u(24,0);u(28,0);
 return sector;
}
