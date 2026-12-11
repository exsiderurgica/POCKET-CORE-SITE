const $=id=>document.getElementById(id);
const colors=["#ff70c8","#ffda49","#c0ed39","#6be0bc","#63d1f1","#ad9bff","#ff9c6a"];
const fx=new Set();let ctx,master,bank=[],factoryLoaded=false,playing=false,step=0,next=0,timer,pitch=0,shift=false,cue=-1,held=-1,cueLeft=0,freeze=-1,recState=0,recStart=0,record=[],replayStart=0,recDown=0;
const patterns=[
[[0,6,10],[4,12],[0,2,4,6,8,10,12,14]],
[[0,3,7,10],[4,12,15],[0,2,5,6,8,10,13,14]],
[[0,5,8,11],[4,12],[0,1,2,6,7,8,9,10,14,15]],
[[0,2,9,14],[4,7,12],[0,2,4,6,8,10,12,14]],
[[0,6,8,13],[4,11,12],[0,1,3,5,7,8,10,12,13,15]]
];
let seed=1234567;function noise(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/2147483648-1}
function synth(){
 const sr=ctx.sampleRate,dur=60/170/4,len=Math.ceil(16*dur*sr);
 return patterns.map((p,b)=>{let buf=ctx.createBuffer(1,len,sr),a=buf.getChannelData(0);
 function add(s,type){let start=Math.round(s*dur*sr),n=Math.min(len-start,Math.round(sr*(type===0?.19:type===1?.15:.07))),prev=0;
 for(let i=0;i<n;i++){let t=i/sr,v=0,w=noise();if(type===0)v=Math.sin(2*Math.PI*(48*t+8*(1-Math.exp(-t*48))))*Math.exp(-t*24)*.73;else if(type===1){v=(w*.58+Math.sin(2*Math.PI*(170+b*12)*t)*.24)*Math.exp(-t*28)*.65}else{v=(w-prev)*Math.exp(-t*72)*.17;prev=w}a[start+i]+=v}}
 p.forEach((list,t)=>list.forEach(s=>add(s,t)));for(let i=0;i<len;i++)a[i]=Math.tanh(a[i]*1.3)*.82;
 let rev=ctx.createBuffer(1,len,sr),r=rev.getChannelData(0);for(let i=0;i<len;i++)r[i]=a[len-1-i];return {buf,rev,beats:4,sourceBpm:170};})
}
async function init(){if(!ctx){ctx=new (window.AudioContext||window.webkitAudioContext)();master=ctx.createGain();let limiter=ctx.createDynamicsCompressor();limiter.threshold.value=-6;limiter.ratio.value=8;master.connect(limiter);limiter.connect(ctx.destination);if(!factoryLoaded)bank=synth()}await ctx.resume();master.gain.value=+$("vol").value/100}
function status(){const p=pitch>0?"+"+pitch:String(pitch);$("display").textContent=$("bpm").value+" BPM · "+String(+$("bank").value+1).padStart(2,"0")+" · "+p+" ST";$("transport").textContent=playing?"PLAY":"STOP";$("motion").textContent=["REC OFF","REC ARM","REC ●","REC END","REC LOOP"][recState];document.querySelector('[data-fx="PLAY"]').classList.toggle("active",playing);document.querySelector('[data-fx="REC"]').classList.toggle("active",recState!==0)}
function values(){return [+$("amen").value,+$("break").value,+$("drop").value]}
function sliceAt(when,index,reverse,rate,length){let b=bank[+$("bank").value],src=ctx.createBufferSource(),g=ctx.createGain();src.buffer=reverse?b.rev:b.buf;src.playbackRate.value=rate;let slices=b.beats*4;index=((index%slices)+slices)%slices;let unit=b.buf.duration/slices,offset=(reverse?slices-1-index:index)*unit;let available=src.buffer.duration-offset;let d=Math.min(length,available/rate);if(d<=.005)return;g.gain.setValueAtTime(0,when);g.gain.linearRampToValueAtTime(.88,when+.003);g.gain.setValueAtTime(.88,when+Math.max(.003,d-.004));g.gain.linearRampToValueAtTime(0,when+d);src.connect(g);g.connect(master);src.start(when,offset);src.stop(when+d+.002)}
function tick(when,s){
 const ix=s%16;let live=values(),used=new Set(fx),manual=cue;
 if(recState===1&&ix===0){recState=2;record=[];recStart=s}
 if((recState===3&&ix===0)||(recState===2&&s-recStart>=64)){recState=4;replayStart=s}
 if(recState===4&&record.length){let r=record[(s-replayStart)%record.length];if(r){r.fx.forEach(x=>used.add(x));if(manual<0)manual=r.cue;live=live.map((v,i)=>r.values[i]??v)}}
 if(recState===2||recState===3){record.push({fx:[...fx],cue:manual,values:live.slice()})}
 if(held>=0&&cue<0){cue=held;cueLeft=4;manual=cue}
 const [a,b,d]=live;let n=bank[+$("bank").value].beats*4,base=s-ix;let slice=s%n,rate=2**(pitch/12)*(+$("bpm").value/bank[+$("bank").value].sourceBpm),roll=1;
 if(manual>=0){slice=(base+manual)%n;if(cue>=0){cue=(cue+1)%16;if(held<0&&--cueLeft<=0)cue=-1}}
 else {if(Math.random()<a/140)slice=(base+Math.floor(Math.random()*16))%n;if(Math.random()<b/155){if(Math.random()<.5)roll=2;else rate*=2**((Math.random()<.5?-3:3)/12)}}
 if(used.has("FREEZE")){if(freeze<0)freeze=slice;slice=freeze}else freeze=-1;
 if(used.has("LONG ROLL")){slice=Math.floor(slice/4)*4;roll=2}if(used.has("LONG FILL")){slice=Math.floor(slice/4)*4;roll=4}if(used.has("ROLL"))roll=2;if(used.has("FILL"))roll=3;
 const silent=used.has("DROP")||(manual<0&&ix>=12&&Math.random()<d/100);
 let dt=60/+$("bpm").value/4;
 if(!silent)for(let k=0;k<roll;k++)sliceAt(when+k*dt/roll,slice,used.has("REV"),rate,dt/roll);
 const delay=Math.max(0,(when-ctx.currentTime)*1000);setTimeout(()=>{if(!playing)return;document.querySelectorAll(".steps i").forEach((el,i)=>el.classList.toggle("on",i===ix));document.querySelectorAll(".pad").forEach(el=>el.classList.toggle("sounding",+el.dataset.cue===Math.floor(slice*16/n)));status()},delay)
}
function schedule(){if(!playing)return;while(next<ctx.currentTime+.095){tick(next,step++);next+=60/+$("bpm").value/4}}
async function transport(){if(playing){playing=false;clearInterval(timer);document.querySelectorAll(".steps i").forEach(e=>e.classList.remove("on"));status();return}try{await init();playing=true;step=0;next=ctx.currentTime+.04;timer=setInterval(schedule,22);schedule();status()}catch(e){$("transport").textContent="AUDIO UNAVAILABLE";console.error(e)}}
function rec(){if(recState===0)recState=1;else if(recState===1)recState=0;else if(recState===2)recState=3;else{recState=0;record=[]}status()}
function down(name,el){if(name==="PLAY")return;if(name==="REC"){recDown=Date.now();return}if(name==="SHIFT")shift=true;else fx.add(name);el.classList.add("active")}
function up(name,el){if(name==="PLAY")return;if(name==="REC"){if(Date.now()-recDown>=1500){recState=0;record=[];status()}else rec();return}if(name==="SHIFT")shift=false;else fx.delete(name);el.classList.remove("active")}
function momentary(el,on,off){let active=false;const start=e=>{if(active)return;active=true;if(e.pointerId!=null)try{el.setPointerCapture(e.pointerId)}catch{}on()};const stop=()=>{if(!active)return;active=false;off()};el.addEventListener("pointerdown",start);["pointerup","pointercancel","lostpointercapture","blur"].forEach(x=>el.addEventListener(x,stop));el.addEventListener("keydown",e=>{if(e.key===" "||e.key==="Enter"){e.preventDefault();start(e)}});el.addEventListener("keyup",e=>{if(e.key===" "||e.key==="Enter"){e.preventDefault();stop()}})}
for(const [id,names] of [["upper",["REV","LONG ROLL","LONG FILL","FREEZE","REC"]],["lower",["PLAY","DROP","ROLL","FILL","SHIFT"]]])for(const name of names){let el=document.createElement("button");el.className="key";el.dataset.fx=name;el.textContent=name;$(id).append(el);if(name==="PLAY")el.addEventListener("click",transport);else momentary(el,()=>down(name,el),()=>up(name,el))}
for(let i=0;i<14;i++){let el=document.createElement("button");el.className="pad";el.dataset.cue=i;el.style.setProperty("--c",colors[i%7]);el.textContent=["C","D","E","F","G","A","B"][i%7];el.setAttribute("aria-label","Cue "+(i+1));$(i<7?"padsLower":"padsUpper").append(el);momentary(el,()=>{held=i;cue=i;cueLeft=4;el.classList.add("active")},()=>{if(held===i)held=-1;el.classList.remove("active")})}
for(let i=0;i<16;i++)$("steps").append(document.createElement("i"));
for(const [id,out] of [["amen","aV"],["break","bV"],["drop","dV"]])$(id).addEventListener("input",()=>{$(out).textContent=$(id).value});
for(const id of ["bank","bpm"])$(id).addEventListener("input",status);
$("vol").addEventListener("input",()=>{if(master)master.gain.setTargetAtTime(+$("vol").value/100,ctx.currentTime,.015)});
for(const [id,d] of [["octDown",-1],["octUp",1]])$(id).addEventListener("click",()=>{if(shift)$("bpm").value=Math.max(60,Math.min(200,+$("bpm").value+d));else pitch=Math.max(-12,Math.min(12,pitch+d));status()});
window.addEventListener("blur",()=>{fx.clear();shift=false;held=-1;document.querySelectorAll(".key:not([data-fx=PLAY]):not([data-fx=REC]),.pad").forEach(el=>el.classList.remove("active"))});status();
for(const [id,d] of [["samplePrev",-1],["sampleNext",1]])$(id).addEventListener("click",()=>{$("bank").value=(+$("bank").value+d+5)%5;status()});
for(const [id,d] of [["volUp",4],["volDown",-4]])$(id).addEventListener("click",()=>{$("vol").value=Math.max(0,Math.min(100,+$("vol").value+d));$("vol").dispatchEvent(new Event("input"))});
async function openZip(bytes){
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);let e=-1;
 for(let p=bytes.length-22;p>=Math.max(0,bytes.length-65557);p--)if(v.getUint32(p,true)===0x06054b50&&p+22+v.getUint16(p+20,true)===bytes.length){e=p;break}
 if(e<0)throw Error("Invalid ZIP directory");let pos=v.getUint32(e+16,true),count=v.getUint16(e+10,true);const entries=new Map();
 for(let i=0;i<count;i++){if(v.getUint32(pos,true)!==0x02014b50)throw Error("Bad ZIP entry");const method=v.getUint16(pos+10,true),size=v.getUint32(pos+20,true),rawSize=v.getUint32(pos+24,true),nl=v.getUint16(pos+28,true),extra=v.getUint16(pos+30,true),comment=v.getUint16(pos+32,true),off=v.getUint32(pos+42,true);let name=new TextDecoder().decode(bytes.subarray(pos+46,pos+46+nl));entries.set(name,{method,size,rawSize,off});pos+=46+nl+extra+comment}
 return async name=>{const a=entries.get(name)||[...entries].find(([k])=>k.endsWith("/"+name))?.[1];if(!a||a.rawSize>40000000)throw Error("Missing or oversized entry "+name);if(v.getUint32(a.off,true)!==0x04034b50)throw Error("Bad ZIP header");let p=a.off+30+v.getUint16(a.off+26,true)+v.getUint16(a.off+28,true),data=bytes.slice(p,p+a.size);if(a.method===8)data=new Uint8Array(await new Response(new Blob([data]).stream().pipeThrough(new DecompressionStream("deflate-raw"))).arrayBuffer());else if(a.method!==0)throw Error("Unsupported compression");if(data.length!==a.rawSize)throw Error("Truncated entry");return data}
}
const digest=async b=>Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",b)),n=>n.toString(16).padStart(2,"0")).join("");
async function importFactory(file){
 if(playing)await transport();
 $("sampleStatus").textContent="Checking original archive and decoding five breaks…";
 try{
  if(file.size>300000000)throw Error("Archive too large");let bytes=new Uint8Array(await file.arrayBuffer());if(await digest(bytes)!=="6f6286ffd2d60a25fe006e79b2a5a2e7a5e2463d012af474a15a51cc1bf192a9")throw Error("Archive does not match the official A9 source ZIP");
  const read=await openZip(bytes);await init();let decoded=[];
  for(const slot of [0,3,7,2,1]){const base="bank2/"+slot;const wav=await read(base+".0.wav"),meta=JSON.parse(new TextDecoder().decode(await read(base+".name.json"))),info=await read(base+".0.wav.info");if(await digest(wav)!==meta.audioSha256)throw Error("Sample hash mismatch");let v=new DataView(info.buffer,info.byteOffset,info.byteLength),size=v.getUint32(0,true),flags=v.getUint32(4,true),sr=flags&16384?88200:44100,channels=flags&32768?2:1,sourceBpm=flags&511||170,seconds=size/(channels*2*sr),beats=Math.round(seconds*sourceBpm/60);
   if(beats<1||beats>16)throw Error("Unexpected loop length");const original=await ctx.decodeAudioData(wav.buffer.slice(wav.byteOffset,wav.byteOffset+wav.byteLength)),rate=original.sampleRate,skip=Math.round(rate*.5),len=Math.round(seconds*rate),buf=ctx.createBuffer(1,len,rate),rev=ctx.createBuffer(1,len,rate),a=buf.getChannelData(0),r=rev.getChannelData(0);for(let i=0;i<len;i++){let val=0;for(let ch=0;ch<original.numberOfChannels;ch++)val+=original.getChannelData(ch)[skip+i]||0;a[i]=val/original.numberOfChannels;r[len-1-i]=a[i]}decoded.push({buf,rev,beats,sourceBpm});
  }
  bank=decoded;factoryLoaded=true;$("sampleStatus").textContent="Original factory source breaks loaded locally: Amen / Funky Drummer / Think About You / Cold Sweat / Ashley's Roachclip. Press PLAY.";status()
 }catch(e){$("sampleStatus").textContent="Import failed: "+e.message+". Previous audio bank retained."}
}
$("loadFactory").addEventListener("click",async()=>{const button=$("loadFactory");button.disabled=true;$("sampleStatus").textContent="Downloading the original factory archive from its official source…";try{const r=await fetch("https://github.com/schollz/_core/releases/download/default-samples/2-ectocore-default-banks.zip",{mode:"cors",referrerPolicy:"no-referrer"});if(!r.ok)throw Error("HTTP "+r.status);await importFactory(await r.blob())}catch(e){$("sampleStatus").textContent="Direct browser download unavailable. Use Get official ZIP, then Import factory ZIP. No audio is uploaded."}finally{button.disabled=false}});
$("factoryZip").addEventListener("change",e=>{const f=e.target.files[0];if(f)void importFactory(f);e.target.value=""});
