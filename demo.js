const $=id=>document.getElementById(id);
const colors=["#ff70c8","#ffda49","#c0ed39","#6be0bc","#63d1f1","#ad9bff","#ff9c6a"];
const fx=new Set();let ctx,master,bank=[],playing=false,step=0,next=0,timer,pitch=0,shift=false,cue=-1,held=-1,cueLeft=0,freeze=-1,recState=0,recStart=0,record=[],replayStart=0,recDown=0;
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
 let rev=ctx.createBuffer(1,len,sr),r=rev.getChannelData(0);for(let i=0;i<len;i++)r[i]=a[len-1-i];return {buf,rev};})
}
async function init(){if(!ctx){ctx=new (window.AudioContext||window.webkitAudioContext)();master=ctx.createGain();let limiter=ctx.createDynamicsCompressor();limiter.threshold.value=-6;limiter.ratio.value=8;master.connect(limiter);limiter.connect(ctx.destination);bank=synth()}await ctx.resume();master.gain.value=+$("vol").value/100}
function status(){const p=pitch>0?"+"+pitch:String(pitch);$("display").textContent=$("bpm").value+" BPM · "+String(+$("bank").value+1).padStart(2,"0")+" · "+p+" ST";$("transport").textContent=playing?"PLAY":"STOP";$("motion").textContent=["REC OFF","REC ARM","REC ●","REC END","REC LOOP"][recState];document.querySelector('[data-fx="PLAY"]').classList.toggle("active",playing);document.querySelector('[data-fx="REC"]').classList.toggle("active",recState!==0)}
function values(){return [+$("amen").value,+$("break").value,+$("drop").value]}
function sliceAt(when,index,reverse,rate,length){let b=bank[+$("bank").value],src=ctx.createBufferSource(),g=ctx.createGain();src.buffer=reverse?b.rev:b.buf;src.playbackRate.value=rate;let unit=b.buf.duration/16,offset=(reverse?15-index:index)*unit;let available=src.buffer.duration-offset;let d=Math.min(length,available/rate);if(d<=.005)return;g.gain.setValueAtTime(0,when);g.gain.linearRampToValueAtTime(.88,when+.003);g.gain.setValueAtTime(.88,when+Math.max(.003,d-.004));g.gain.linearRampToValueAtTime(0,when+d);src.connect(g);g.connect(master);src.start(when,offset);src.stop(when+d+.002)}
function tick(when,s){
 const ix=s%16;let live=values(),used=new Set(fx),manual=cue;
 if(recState===1&&ix===0){recState=2;record=[];recStart=s}
 if((recState===3&&ix===0)||(recState===2&&s-recStart>=64)){recState=4;replayStart=s}
 if(recState===4&&record.length){let r=record[(s-replayStart)%record.length];if(r){r.fx.forEach(x=>used.add(x));if(manual<0)manual=r.cue;live=live.map((v,i)=>r.values[i]??v)}}
 if(recState===2||recState===3){record.push({fx:[...fx],cue:manual,values:live.slice()})}
 if(held>=0&&cue<0){cue=held;cueLeft=4;manual=cue}
 const [a,b,d]=live;let slice=ix,rate=2**(pitch/12),roll=1;
 if(manual>=0){slice=manual%16;if(cue>=0){cue=(cue+1)%16;if(held<0&&--cueLeft<=0)cue=-1}}
 else {if(Math.random()<a/140)slice=Math.floor(Math.random()*16);if(Math.random()<b/155){if(Math.random()<.5)roll=2;else rate*=2**((Math.random()<.5?-3:3)/12)}}
 if(used.has("FREEZE")){if(freeze<0)freeze=slice;slice=freeze}else freeze=-1;
 if(used.has("LONG ROLL")){slice=Math.floor(slice/4)*4;roll=2}if(used.has("LONG FILL")){slice=Math.floor(slice/4)*4;roll=4}if(used.has("ROLL"))roll=2;if(used.has("FILL"))roll=3;
 const silent=used.has("DROP")||(manual<0&&ix>=12&&Math.random()<d/100);
 let dt=60/+$("bpm").value/4;
 if(!silent)for(let k=0;k<roll;k++)sliceAt(when+k*dt/roll,slice,used.has("REV"),rate,dt/roll);
 const delay=Math.max(0,(when-ctx.currentTime)*1000);setTimeout(()=>{if(!playing)return;document.querySelectorAll(".steps i").forEach((el,i)=>el.classList.toggle("on",i===ix));status()},delay)
}
function schedule(){if(!playing)return;while(next<ctx.currentTime+.095){tick(next,step++);next+=60/+$("bpm").value/4}}
async function transport(){if(playing){playing=false;clearInterval(timer);document.querySelectorAll(".steps i").forEach(e=>e.classList.remove("on"));status();return}try{await init();playing=true;step=0;next=ctx.currentTime+.04;timer=setInterval(schedule,22);schedule();status()}catch(e){$("transport").textContent="AUDIO UNAVAILABLE";console.error(e)}}
function rec(){if(recState===0)recState=1;else if(recState===1)recState=0;else if(recState===2)recState=3;else{recState=0;record=[]}status()}
function down(name,el){if(name==="PLAY")return;if(name==="REC"){recDown=Date.now();return}if(name==="SHIFT")shift=true;else fx.add(name);el.classList.add("active")}
function up(name,el){if(name==="PLAY")return;if(name==="REC"){if(Date.now()-recDown>=1500){recState=0;record=[];status()}else rec();return}if(name==="SHIFT")shift=false;else fx.delete(name);el.classList.remove("active")}
function momentary(el,on,off){let active=false;const start=e=>{if(active)return;active=true;if(e.pointerId!=null)try{el.setPointerCapture(e.pointerId)}catch{}on()};const stop=()=>{if(!active)return;active=false;off()};el.addEventListener("pointerdown",start);["pointerup","pointercancel","lostpointercapture","blur"].forEach(x=>el.addEventListener(x,stop));el.addEventListener("keydown",e=>{if(e.key===" "||e.key==="Enter"){e.preventDefault();start(e)}});el.addEventListener("keyup",e=>{if(e.key===" "||e.key==="Enter"){e.preventDefault();stop()}})}
for(const [id,names] of [["upper",["REV","LONG ROLL","LONG FILL","FREEZE","REC"]],["lower",["PLAY","DROP","ROLL","FILL","SHIFT"]]])for(const name of names){let el=document.createElement("button");el.className="key";el.dataset.fx=name;el.textContent=name;$(id).append(el);if(name==="PLAY")el.addEventListener("click",transport);else momentary(el,()=>down(name,el),()=>up(name,el))}
for(let i=0;i<14;i++){let el=document.createElement("button");el.className="pad";el.style.setProperty("--c",colors[i%7]);el.textContent=String(i+1).padStart(2,"0");el.setAttribute("aria-label","Cue "+(i+1));$("pads").append(el);momentary(el,()=>{held=i;cue=i;cueLeft=4;el.classList.add("active")},()=>{if(held===i)held=-1;el.classList.remove("active")})}
for(let i=0;i<16;i++)$("steps").append(document.createElement("i"));
for(const [id,out] of [["amen","aV"],["break","bV"],["drop","dV"]])$(id).addEventListener("input",()=>{$(out).textContent=$(id).value});
for(const id of ["bank","bpm"])$(id).addEventListener("input",status);
$("vol").addEventListener("input",()=>{if(master)master.gain.setTargetAtTime(+$("vol").value/100,ctx.currentTime,.015)});
for(const [id,d] of [["octDown",-1],["octUp",1]])$(id).addEventListener("click",()=>{if(shift)$("bpm").value=Math.max(60,Math.min(200,+$("bpm").value+d));else pitch=Math.max(-24,Math.min(24,pitch+d*12));status()});
window.addEventListener("blur",()=>{fx.clear();shift=false;held=-1;document.querySelectorAll(".key:not([data-fx=PLAY]):not([data-fx=REC]),.pad").forEach(el=>el.classList.remove("active"))});status();