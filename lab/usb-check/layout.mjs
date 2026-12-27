// Parse partition table obtained read-only from certified ESP32-S3 ROM path.
// The production writer must use an independently approved profile/fingerprint;
// matching a label alone can NEVER authorize writing.
export const BANK_SIZE=1048576+4096, SECTOR=4096, TABLE_ADDRESS=0x8000;
export function parseTable(bytes,flashSize){
 if(!(bytes instanceof Uint8Array)||bytes.length<32||bytes.length>4096||!Number.isSafeInteger(flashSize)||flashSize<0x10000)throw Error('Invalid table input');
 const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),parts=[];
 let terminated=false;
 for(let p=0;p+32<=bytes.length&&p<0xc00;p+=32){
  const magic=view.getUint16(p,true);
  if(magic===0xffff||magic===0xebeb){terminated=true;break}
  if(magic!==0x50aa)throw Error('Invalid partition magic');
  const type=bytes[p+2],subtype=bytes[p+3],address=view.getUint32(p+4,true),size=view.getUint32(p+8,true),flags=view.getUint32(p+28,true);
  const labelBytes=bytes.subarray(p+12,p+28);let len=labelBytes.indexOf(0);if(len<0)len=labelBytes.length;
  const label=String.fromCharCode(...labelBytes.subarray(0,len));
  if(!/^[a-zA-Z0-9_-]+$/.test(label)||parts.some(x=>x.label===label)||!size||address<0x9000||address%SECTOR||size%SECTOR||address+size>flashSize||(type===0&&address%65536))throw Error('Invalid partition '+label);
  parts.push({type,subtype,address,size,label,flags});
 }
 if(!terminated||!parts.length)throw Error('Unterminated partition table');
 const sorted=[...parts].sort((a,b)=>a.address-b.address);
 for(let i=1;i<sorted.length;i++)if(sorted[i-1].address+sorted[i-1].size>sorted[i].address)throw Error('Overlapping partitions');
 return parts;
}
export function identifyBankRegions(parts){
 const labels=['pocket_bank_a','pocket_bank_b'];
 const found=labels.map(label=>parts.find(p=>p.label===label));
 if(!found.every(p=>p&&p.type===1&&p.subtype===0x40&&p.size===BANK_SIZE&&p.flags===0))return null;
 return found;
}
export async function tableFingerprint(bytes){
 const hash=await crypto.subtle.digest('SHA-256',bytes);
 return Array.from(new Uint8Array(hash),x=>x.toString(16).padStart(2,'0')).join('');
}
