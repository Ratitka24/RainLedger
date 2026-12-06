"""Check actual transitive dependencies from the host preprocessor."""
import subprocess,shlex
from pathlib import Path
for layer in ['Devices','App']:
    for file in (Path('firmware')/layer).glob('*.[ch]'):
        out=subprocess.check_output(['cc','-MM','-Ifirmware/App','-Ifirmware/Devices',file],text=True)
        for token in shlex.split(out.replace('\\\n',' '))[1:]:
            p=Path(token).resolve()
            if p.name == "SDKSettings.json" and any(part.endswith(".sdk") for part in p.parts): continue
            if not p.is_relative_to((Path('firmware')/layer).resolve()):
                raise SystemExit(f'{file} -> {p} crosses the layer boundary')
print('PASS portable headers and transitive dependencies')
