#!/usr/bin/env python3
"""Extract five approved DivKid samples from verified converter output; app-only bank."""
import hashlib,json,pathlib,sys
d=pathlib.Path(sys.argv[1]);out=pathlib.Path(sys.argv[2])
m=json.loads((d/'factory-manifest.json').read_text());b=(d/'factory-bank.bin').read_bytes()
assert hashlib.sha256(b).hexdigest()==m['bank_sha256']
assert m['sample_rate']==32000 and m['bpm']==170
wanted=[(0,'DivKid_Amen_'),(3,'DivKid_FunkyDrummer_'),(7,'DivKid_ThinkAboutYou_'),(2,'DivKid_ColdSweat_'),(1,'DivKid_AshleysRoachclip_')]
blob=bytearray();rows=[];metadata=[]
for slot,name in wanted:
 e=next(e for e in m['entries'] if e['bank']==2 and e['slot']==slot)
 assert e['name'].startswith(name) and 1<=e['beats']<=16
 data=b[e['offset']:e['offset']+e['bytes']];assert len(data)==e['bytes']
 rows.append('{%du,%du,%du,%du},'%(len(blob),len(data),e['frames'],e['beats']))
 metadata.append(dict(name=e['name'],source_bpm=e['source_bpm'],beats=e['beats'],frames=e['frames'],sha256=hashlib.sha256(data).hexdigest()))
 blob+=data
(out/'performance_bank.bin').write_bytes(blob)
(out/'performance_bank_generated.h').write_text('#pragma once\n#include <stdint.h>\n#define PERF_BANK_BYTES %du\ntypedef struct {uint32_t offset,bytes,frames,beats;} perf_entry;\nstatic const perf_entry perf_entries[5]={\n'%len(blob)+'\n'.join(rows)+'\n};\n')
(d/'performance-manifest.json').write_text(json.dumps({'samples':metadata,'rate':32000,'bpm':170,'bytes':len(blob),'sha256':hashlib.sha256(blob).hexdigest()},indent=2))
print('PERFORMANCE BANK',len(blob),[e['name'] for e in metadata])
