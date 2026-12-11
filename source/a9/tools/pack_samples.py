#!/usr/bin/env python3
"""Build a candidate independent sample bank. Never communicates with hardware."""
import argparse, array, hashlib, json, pathlib, struct, sys, wave
STEPS=(7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767)
IDX=(-1,-1,-1,-1,2,4,6,8)
BLOCK=256; FRAMES=505; MAX=0xDF0000
def clamp(v,a,b):return max(a,min(b,v))
def step(code,p,i):
 s=STEPS[i]; d=(s>>3)+((s>>2) if code&1 else 0)+((s>>1) if code&2 else 0)+(s if code&4 else 0)
 return clamp(p-d if code&8 else p+d,-32768,32767),clamp(i+IDX[code&7],0,88)
def encode(samples):
 if not samples:return b''
 out=bytearray(); idx=0
 for j in range(0,len(samples),FRAMES):
  x=list(samples[j:j+FRAMES]); x.extend([x[-1]]*(FRAMES-len(x)))
  p=x[0]; out+=struct.pack('<hBB',p,idx,0); codes=[]
  for v in x[1:]:
   d=v-p; code=8 if d<0 else 0; d=abs(d); s=STEPS[idx]
   if d>=s:code|=4;d-=s
   if d>=s>>1:code|=2;d-=s>>1
   if d>=s>>2:code|=1
   p,idx=step(code,p,idx);codes.append(code)
  out.extend(codes[k]|(codes[k+1]<<4) for k in range(0,len(codes),2))
 return bytes(out)
def readwav(path):
 with wave.open(str(path),'rb') as w:
  if w.getsampwidth()!=2 or w.getframerate()!=32000 or w.getnchannels() not in (1,2):raise ValueError(f'{path}: use 32kHz 16-bit PCM mono/stereo')
  n=w.getnchannels(); a=array.array('h',w.readframes(w.getnframes()))
  if sys.byteorder!='little':a.byteswap()
  if n==2:a=array.array('h',((a[i]+a[i+1])//2 for i in range(0,len(a),2)))
  return a
def main():
 p=argparse.ArgumentParser();p.add_argument('input',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args(); files=sorted(a.input.rglob('*.wav'))
 if not files:raise SystemExit('No WAV files found')
 blob=bytearray();entries=[]
 for f in files:
  pcm=readwav(f)
  if not pcm:raise SystemExit(f'Empty file {f}')
  b=encode(pcm);entries.append(dict(name=str(f.relative_to(a.input)),offset=len(blob),bytes=len(b),frames=len(pcm),slices=[i*len(pcm)//16 for i in range(17)]));blob+=b
  if len(blob)>MAX:raise SystemExit('Bank exceeds theoretical free flash area; nothing written')
 a.output.mkdir(parents=True,exist_ok=True);(a.output/'samples.adpcm').write_bytes(blob);(a.output/'manifest.json').write_text(json.dumps(dict(format='EXS-IMA505-v1',sample_rate=32000,block_bytes=BLOCK,block_frames=FRAMES,bytes=len(blob),sha256=hashlib.sha256(blob).hexdigest(),samples=entries),indent=2));print(f'{len(entries)} samples; {len(blob)} bytes. OFFLINE ONLY, DO NOT FLASH.')
if __name__=='__main__':main()
