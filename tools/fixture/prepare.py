"""Prepare a stand with a disposable, isolated raw medium. Never overwrite a run."""
import json,struct,zlib,sys,shutil,hashlib
from pathlib import Path
out=Path(sys.argv[1]);case=int(sys.argv[2])
out.mkdir(parents=True,exist_ok=False)
d=json.load(open('diagram.json'))
d['parts']=[p for p in d['parts'] if p['id'] not in ('bucket','scale') and not(case==8 and p['id']=='sd')]
d['parts'].append(dict(type='chip-rain',id='jig',left=-180,top=130,attrs=dict(scenario=str(case))))
d['connections']=[c for c in d['connections'] if not c[1].startswith(('bucket:','scale:')) and c[0]!='$serialMonitor:TX' and not(case==8 and c[1].startswith('sd:'))]
for c in d['connections']:
    if c[1]=='la:D6': c[0]='nucleo:PB5'
for p in d['parts']:
    if p['id']=='la': p['attrs']['channelNames']='DUMP,WRITE,TX,LED,TIP,ADC,ANSWER,RX'
for sig,pin in [('TIP','PA10'),('LEVEL','PA0'),('CLAMP','PB9'),('TX','PA3'),('GND','GND.1')]:
    d['connections'].append(['jig:'+sig,'nucleo:'+pin,'purple',[]])
(out/'diagram.json').write_text(json.dumps(d,indent=2))
toml=Path('wokwi.toml').read_text().replace('firmware/build/','')
if case==8: toml=toml.split('[[sdcard]]')[0]
(out/'wokwi.toml').write_text(toml+'\n[[chip]]\nname="rain"\nbinary="rain.chip.wasm"\n')
for p in ['firmware/build/firmware.elf','firmware/build/firmware.hex','tools/fixture/rain.chip.json']:
    shutil.copy2(p,out)
shutil.copy2('tools/fixture/scenario.chip.wasm',out/'rain.chip.wasm')
if len(sys.argv)>3:
    data=bytearray(Path(sys.argv[3]).read_bytes())
else:
    data=bytearray(8*1024*1024)
    for i in range(1,33):
        price=100+(i%3)*100
        head=struct.pack('<9I',0x5241494e,i,i*10000,i*10000+400,2,2*price,36*price,99750,210).ljust(508,b'\0')
        p=(64+i)*512
        data[p:p+512]=head+struct.pack('<I',zlib.crc32(head))
if case!=8:
    (out/'rain.img').write_bytes(data)
    (out/'input.sha256').write_text(hashlib.sha256(data).hexdigest()+'\n')
