"""Assemble an isolated measurement directory from the current ARM build."""
import sys, json, shutil
from pathlib import Path
dest=Path(sys.argv[1])
dest.mkdir(parents=True,exist_ok=False)
d=json.loads(Path('diagram.json').read_text())
d['parts']=[p for p in d['parts'] if p['id'] not in ('bucket','scale')]
d['parts'].append(dict(type='chip-rain',id='jig',left=-180,top=130,attrs={}))
d['connections']=[c for c in d['connections'] if not c[1].startswith(('bucket:','scale:'))]
for signal,pin in [('TIP','PA10'),('LEVEL','PA0'),('CLAMP','PB9'),('GND','GND.1')]:
    d['connections'].append(['jig:'+signal,'nucleo:'+pin,'purple',[]])
(dest/'diagram.json').write_text(json.dumps(d,indent=2))
(dest/'wokwi.toml').write_text(Path('wokwi.toml').read_text().replace('firmware/build/','')+'\n[[chip]]\nname="rain"\nbinary="rain.chip.wasm"\n')
for p in ['firmware/build/firmware.elf','firmware/build/firmware.hex','tools/fixture/rain.chip.json','tools/fixture/rain.chip.wasm']:
    shutil.copy2(p,dest)
