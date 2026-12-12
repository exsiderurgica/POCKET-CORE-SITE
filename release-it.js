const $=id=>document.getElementById(id);
const API="https://abacus.jasoncameron.dev",NS="exsiderurgica-pocket-core-site-4b9d23";
async function count(key,action="get"){const c=new AbortController(),timeout=setTimeout(()=>c.abort(),8000);try{const r=await fetch(API+"/"+action+"/"+NS+"/"+key,{cache:"no-store",signal:c.signal,referrerPolicy:"no-referrer"});if(action==="get"&&r.status===404){$(key).textContent="0";return}if(!r.ok)throw Error("HTTP "+r.status);const data=await r.json(),n=Number(data.value);if(!Number.isSafeInteger(n)||n<0)throw Error("Counter");$(key).textContent=n.toLocaleString("en-US")}finally{clearTimeout(timeout)}}
let counted=false;try{counted=sessionStorage.getItem(NS)==="1";if(!counted)sessionStorage.setItem(NS,"1")}catch{}
Promise.allSettled([count("visits",counted?"get":"hit"),count("downloads")]).then(results=>{$("statsStatus").textContent=results.some(r=>r.status==="rejected")?"Alcuni contatori sono temporaneamente non disponibili.":"Totali pubblici aggiornati."});
let release=null,busy=false;
const valid=m=>m&&m.approved===true&&m.hardware==="synido-scale-pocket"&&m.version==="V1.0 GOLD / A15 R2"&&m.commit==="62f6912dbd4cebcfd69675c31510317009675999"&&m.validation==="hardware-tested-recovery-verified"&&m.filename==="POCKET_CORE_V1_GOLD_INSTALL.zip"&&m.path==="firmware/"+m.filename&&/^[a-f0-9]{64}$/.test(m.sha256)&&Number.isSafeInteger(m.bytes)&&m.bytes>0&&m.bytes<30000000&&m.notices===true;
function enable(){$("download").disabled=busy||!release||!["model","backup","power"].every(id=>$(id).checked)}
for(const id of ["model","backup","power"])$(id).addEventListener("change",enable);
async function load(){try{const r=await fetch("./release.json",{cache:"no-store"});if(!r.ok)throw Error();const m=await r.json();if(valid(m)&&globalThis.crypto?.subtle){release=m;$("releaseStatus").textContent="PRONTO / Completa i controlli di sicurezza per verificare l'installer."}else $("releaseStatus").textContent="BLOCCATO / Installer pubblico non ancora verificato."}catch{$("releaseStatus").textContent="BLOCCATO / Manifest release non disponibile."}enable()}
$("download").addEventListener("click",()=>{if(!$("download").disabled)$("support").showModal()});
$("cancel").addEventListener("click",()=>$("support").close());
$("free").addEventListener("click",async()=>{if(!release||busy||!["model","backup","power"].every(id=>$(id).checked))return;$("support").close();busy=true;enable();try{$("releaseStatus").textContent="Verifica SHA-256 e dimensione del pacchetto…";const r=await fetch("./"+release.path,{cache:"no-store"});if(!r.ok)throw Error("Package unavailable");const bytes=await r.arrayBuffer();if(bytes.byteLength!==release.bytes)throw Error("Size mismatch");const hash=Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",bytes)),n=>n.toString(16).padStart(2,"0")).join("");if(hash!==release.sha256)throw Error("SHA-256 mismatch");const url=URL.createObjectURL(new Blob([bytes],{type:"application/zip"})),a=document.createElement("a");a.href=url;a.download=release.filename;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),60000);$("releaseStatus").textContent="VERIFICATO / Download avviato. Leggi le istruzioni prima di collegare lo strumento.";count("downloads","hit").catch(()=>{$("statsStatus").textContent="Aggiornamento del contatore download non confermato."})}catch(e){$("releaseStatus").textContent="BLOCCATO / "+e.message+". Non installare."}finally{busy=false;enable()}});
load();
// Experimental download is separate from the verified-release manifest.
const expButton=$("experimentalDownload"),expConsent=$("experimentalConsent"),expDialog=$("experimentalSupport");
if(expButton&&expConsent&&expDialog){
 const refreshExp=()=>{expButton.disabled=!expConsent.checked||!["model","backup","power"].every(id=>$(id).checked)};
 for(const id of ["model","backup","power","experimentalConsent"])$(id).addEventListener("change",refreshExp);
 expButton.addEventListener("click",()=>{refreshExp();if(!expButton.disabled)expDialog.showModal()});
 $("experimentalCancel").addEventListener("click",()=>expDialog.close());
 $("experimentalFree").addEventListener("click",e=>{refreshExp();if(expButton.disabled){e.preventDefault();return}expDialog.close();count("downloads","hit").catch(()=>{$("statsStatus").textContent="Aggiornamento del contatore download non confermato."})});
 refreshExp();
}
