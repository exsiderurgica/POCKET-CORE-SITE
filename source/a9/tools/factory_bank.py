#!/usr/bin/env python3
"""Private local conversion of official factory pack. No synthetic substitutes."""
import hashlib,io,json,math,pathlib,re,struct,subprocess,sys,tempfile,wave,zipfile
ARCHIVE_SHA="6f6286ffd2d60a25fe006e79b2a5a2e7a5e2463d012af474a15a51cc1bf192a9"
BANK_BASE=0x210000
BANK_MAX=0x1000000-BANK_BASE
LAYOUT=[16,16,8,8,8,8,8,8,6]
TARGET=170
def require(x,msg):
    if not x: raise ValueError(msg)
def data_chunk(b):
    require(b[:4]==b'RIFF' and b[8:12]==b'WAVE','bad encoded WAV')
    p=12
    while p+8<=len(b):
        tag,n=struct.unpack_from('<4sI',b,p);p+=8
        require(p+n<=len(b),'bad RIFF chunk')
        if tag==b'data':return b[p:p+n]
        p+=n+(n&1)
    raise ValueError('missing data chunk')
def tempo_chain(r):
    filters=[]
    while r>2: filters.append('atempo=2');r/=2
    while r<.5: filters.append('atempo=0.5');r*=2
    return filters+['atempo=%.10f'%r]
def ff(args,pcm):
    return subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-nostdin']+args,input=pcm,stdout=subprocess.PIPE,check=True).stdout
def read_entry(z,bank,slot,read_audio=False):
    base=f'bank{bank}/{slot}.0.wav'
    info=z.read(base+'.info');size,flags=struct.unpack_from('<II',info);rate=88200 if flags&16384 else 44100;channels=2 if flags&32768 else 1;bpm=flags&511
    name=json.loads(z.read(f'bank{bank}/{slot}.name.json'))
    require(size>0 and size%(channels*2)==0,'unaligned source metadata')
    frames=size//(channels*2);duration=frames/rate
    beats=max(1,min(128,round(duration*(bpm or TARGET)/60)))
    e=dict(bank=bank,slot=slot,name=name['name'],source_bpm=bpm,source_frames=frames,source_rate=rate,channels=channels,beats=beats,duration=duration)
    if read_audio:
        wbytes=z.read(base)
        require(hashlib.sha256(wbytes).hexdigest()==name['audioSha256'],'source hash mismatch '+base)
        with wave.open(io.BytesIO(wbytes),'rb') as w:
            require((w.getframerate(),w.getnchannels(),w.getsampwidth(),w.getnframes())==(rate,channels,2,frames+rate),'WAV/metadata mismatch '+base)
            w.setpos(rate//2);pcm=w.readframes(frames)
        require(len(pcm)==size,'truncated PCM')
        return e,pcm
    return e
def main():
    archive=pathlib.Path(sys.argv[1]);out=pathlib.Path(sys.argv[2]);main_dir=pathlib.Path(sys.argv[3])
    with archive.open('rb') as h:require(hashlib.file_digest(h,'sha256').hexdigest()==ARCHIVE_SHA,'official ZIP hash mismatch')
    out.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(archive) as z:
        entries=[read_entry(z,b,s) for b,n in enumerate(LAYOUT,1) for s in range(n)]
        require(len(entries)==86,'unexpected bank count')
        for rate in (32000,24000,22050,16000,12000):
            estimate=64+sum(math.ceil(round(e['beats']*60/TARGET*rate)/505)*256 for e in entries)
            if estimate<=BANK_MAX:break
        else:raise ValueError('complete bank cannot fit')
        print('Factory count:',len(entries),'output sample rate:',rate,'estimated bytes:',estimate,flush=True)
        blob=bytearray(64);default=None
        with tempfile.TemporaryDirectory() as td:
            for e in entries:
                _,pcm=read_entry(z,e['bank'],e['slot'],True)
                frames=round(e['beats']*60/TARGET*rate)
                ratio=e['duration']/(frames/rate)
                filt=','.join(tempo_chain(ratio)+[f'aresample={rate}',f'apad=whole_len={frames}',f'atrim=end_sample={frames}'])
                inp=['-f','s16le','-ar',str(e['source_rate']),'-ac',str(e['channels']),'-i','pipe:0']
                raw=ff(inp+['-ac','1','-af',filt,'-ar',str(rate),'-f','s16le','pipe:1'],pcm)
                require(len(raw)==frames*2,'tempo conversion length mismatch')
                pad=(-frames)%505;raw+=raw[-2:]*pad
                wav=pathlib.Path(td)/'encoded.wav'
                subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','s16le','-ar',str(rate),'-ac','1','-i','pipe:0','-c:a','adpcm_ima_wav','-block_size','256',str(wav)],input=raw,check=True)
                payload=data_chunk(wav.read_bytes())
                require(len(payload)==math.ceil(frames/505)*256,'ADPCM block count mismatch')
                require(all(payload[i+2]<=88 and payload[i+3]==0 for i in range(0,len(payload),256)),'bad IMA headers')
                e.update(offset=len(blob),bytes=len(payload),frames=frames,output_rate=rate,tempo_ratio=ratio)
                blob+=payload
                if e['bank']==2 and e['slot']==0:
                    require('DivKid_Amen' in e['name'] and e['beats']==16 and e['source_bpm']==131,'default is not verified Amen')
                    default=e.copy();(main_dir/'factory_amen.adpcm').write_bytes(payload)
                print(e['bank'],e['slot'],e['name'],e['beats'],frames,len(payload),flush=True)
    require(default and len(blob)<=BANK_MAX,'bank invalid or too large')
    digest=hashlib.sha256(blob[64:]).digest();blob[:8]=b'EXSAM4B1';blob[8:40]=digest;struct.pack_into('<IIII',blob,40,len(blob),len(entries),rate,TARGET)
    (out/'factory-bank.bin').write_bytes(blob)
    meta=dict(format='EXSAM4B1',archive_sha256=ARCHIVE_SHA,bank_sha256=hashlib.sha256(blob).hexdigest(),base=BANK_BASE,bytes=len(blob),sample_rate=rate,bpm=TARGET,default=16,entries=entries)
    (out/'factory-manifest.json').write_text(json.dumps(meta,indent=2,ensure_ascii=False)+'\n')
    h=['#pragma once','#include <stdint.h>',f'#define FACTORY_BASE {BANK_BASE}u',f'#define FACTORY_BYTES {len(blob)}u',f'#define FACTORY_RATE {rate}u','#define FACTORY_COUNT 86u','#define FACTORY_DEFAULT 16u',f"#define FACTORY_AMEN_FRAMES {default['frames']}u",f"#define FACTORY_AMEN_BEATS {default['beats']}u",'static const uint8_t factory_id[40]={'+','.join(str(x) for x in blob[:40])+'};','typedef struct {uint32_t offset,bytes,frames,beats;} factory_entry;','static const factory_entry factory_entries[86]={']
    h += ['{%du,%du,%du,%du},'%(e['offset'],e['bytes'],e['frames'],e['beats']) for e in entries]
    h += ['};']
    (main_dir/'factory.h').write_text('\n'.join(h)+'\n')
    print('FACTORY VERIFIED',len(entries),len(blob),meta['bank_sha256'])
if __name__=='__main__':main()
