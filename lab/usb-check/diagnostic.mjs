import {parseTable, identifyBankRegions,tableFingerprint,TABLE_ADDRESS} from './layout.mjs';
import {TOOLING} from './tooling.mjs';
const $=id=>document.getElementById(id);
let lib,serial,transport,report,mode,usbSerial;
const filters=[{usbVendorId:0x303a}]; // ESP32-S3 ROM is 303a:1001; do not constrain to a single PID.
const alternate=document.createElement('button');alternate.id='connect-usb';alternate.type='button';alternate.className='secondary';alternate.textContent='PROVA WEBUSB / OTG';alternate.hidden=true;alternate.disabled=true;
$('connect').after(alternate);
const log=s=>{$('log').textContent+=String(s)+'\n';$('log').scrollTop=$('log').scrollHeight};
const status=s=>{$('status').textContent=s};
async function verifiedModule(spec){
 const res=await fetch(spec.url,{cache:'no-store',credentials:'omit',referrerPolicy:'no-referrer'});
 if(!res.ok)throw Error('HTTP '+res.status+' per la libreria '+spec.name);
 const bytes=new Uint8Array(await res.arrayBuffer());
 if(await tableFingerprint(bytes)!==spec.sha256)throw Error('Hash non valido: '+spec.name+'. Nessun accesso USB consentito.');
 const url=URL.createObjectURL(new Blob([bytes],{type:'text/javascript'}));
 try{return await import(url)}finally{URL.revokeObjectURL(url)}
}
try{
 if(!isSecureContext)throw Error('Serve HTTPS o localhost.');
 if(!navigator.serial&&!navigator.usb)throw Error('Browser privo di API USB compatibili.');
 lib=await verifiedModule(TOOLING.esptool);
 serial=navigator.serial;mode='Web Serial';
 if(navigator.usb){try{usbSerial=(await verifiedModule(TOOLING.polyfill)).serial}catch(e){if(!serial)throw e;log('WebUSB non disponibile: '+e.message)}}
 if(!serial){serial=usbSerial;mode='WebUSB / OTG'}
 if(navigator.serial&&usbSerial?.requestPort){alternate.hidden=false;alternate.disabled=false}
 if(!serial?.requestPort||typeof lib.ESPLoader!=='function'||typeof lib.Transport!=='function')throw Error('API USB non disponibile.');
 status('Pronto · '+mode);$('log').textContent='Le librerie hanno superato la verifica SHA-256. Nessuna scrittura abilitata.\n';$('connect').disabled=false;
}catch(e){status('Non disponibile');$('log').textContent=e.message+'\nNessun accesso USB effettuato.'}
async function connect(selectedSerial,selectedMode){
 mode=selectedMode;
 $('connect').disabled=true;alternate.disabled=true;$('save').disabled=true;$('summary').hidden=true;$('log').textContent='';status('Seleziona il Pocket…');
 report={format:'pocket-core-layout-diagnostic-v2',transport:mode,writeAuthorized:false,complete:false,errors:[]};
 let selected=false;
 try{
  log('Trasporto: '+mode+' · filtro Espressif 303A (tutti i PID)');
  const port=await selectedSerial.requestPort({filters});
  const info=port.getInfo?.()||{};report.usb={vendorId:info.usbVendorId??null,productId:info.usbProductId??null};
  if(info.usbVendorId!==undefined&&info.usbVendorId!==0x303a)throw Error('Dispositivo non Espressif.');
  selected=true;transport=new lib.Transport(port,false);
  const loader=new lib.ESPLoader({transport,baudrate:115200,terminal:{clean(){},writeLine:log,write:s=>{$('log').textContent+=s}},debugLogging:false});
  status('Connessione ROM…');const chip=await loader.main('no_reset');report.chip=String(chip);
  if(!/ESP32-S3/i.test(chip))throw Error('Chip non previsto: '+chip);
  const size=await loader.detectFlashSize();if(!size)throw Error('Capacità flash non determinata.');
  const bytes=loader.flashSizeBytes(size);if(!Number.isSafeInteger(bytes)||bytes<0x10000)throw Error('Capacità flash non valida.');
  report.flashSize=size;report.flashBytes=bytes;
  try{
   // Use cached ROM security response from chip detection; never write eFuses.
   const sec=await loader.getSecurityInfo(true);
   if(!sec||typeof sec!=='object')throw Error('Risposta assente');
   report.security=sec;
  }catch(e){report.errors.push('Security information: '+e.message);log('Informazioni sicurezza non disponibili.')}
  status('Lettura della tabella partizioni…');
  const table=await loader.readFlash(TABLE_ADDRESS,4096);if(table.length!==4096)throw Error('Lettura tabella incompleta.');
  report.partitionTableAddress=TABLE_ADDRESS;report.partitionTableSHA256=await tableFingerprint(table);
  // Only metadata is read. Raw audio, application code, and personal samples are never read.
  const parts=parseTable(table,bytes);
  report.partitions=parts;report.bankLayoutPresent=!!identifyBankRegions(parts);
  report.complete=Boolean(report.security)&&report.errors.length===0;
  $('chip').textContent=report.chip;$('flash').textContent=size;$('count').textContent=String(parts.length);$('transport').textContent=mode;$('summary').hidden=false;
  status(report.complete?'Diagnostica completata. Salva il report.':'Diagnostica parziale. Salva il report.');
  log(parts.map(p=>p.label+' · 0x'+p.address.toString(16)+' · '+p.size+' bytes').join('\n'));
 }catch(e){report.errors.push(e.message);status('Test non completato');log('STOP: '+e.message)}
 finally{
  if(transport)try{await transport.disconnect()}catch(e){report.errors.push('Disconnect: '+e.message);log('Disconnessione: '+e.message)}
  transport=null;$('connect').disabled=false;alternate.disabled=!usbSerial;$('save').disabled=false;
  log(selected?'Nessuna scrittura flash. Riavvia il Pocket normalmente.':'Nessun dispositivo selezionato.');
 }
}
$('connect').onclick=()=>connect(serial,navigator.serial?'Web Serial':'WebUSB / OTG');
alternate.onclick=()=>connect(usbSerial,'WebUSB / OTG');
$('save').onclick=()=>{if(!report)return;const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'}));const a=document.createElement('a');a.href=url;a.download='pocket-core-layout.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),2000)};
