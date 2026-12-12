#!/usr/bin/env python3
# Original synthetic test material, NOT an Ectocore factory loop.
from pathlib import Path
import math,random,struct,sys
from pack_samples import encode
p=Path(sys.argv[1]);r=random.Random(741);sr=32000;bpm=170;n=round(sr*240/bpm);step=n/16;pcm=[]
for i in range(n):
 k=min(15,int(i/step));t=(i-round(k*step))/sr;t=max(0,t);noise=r.uniform(-1,1);v=0.11*noise*math.exp(-t*75)
 if k in (0,3,7,10):v+=.7*math.sin(2*math.pi*(49*t+2.3*(1-math.exp(-t*35))))*math.exp(-t*15)
 if k in (4,8,12,15):v+=(.36*noise+.22*math.sin(2*math.pi*183*t))*math.exp(-t*32)
 pcm.append(round(max(-.95,min(.95,v))*32767))
p.write_bytes(encode(pcm));p.with_suffix('.h').write_text('#define DEMO_FRAMES %du\n'%len(pcm))
