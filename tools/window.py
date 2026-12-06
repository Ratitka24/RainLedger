"""Extract Wokwi VCD channels in [start,end] ns, preserving edge order and initial levels."""
import sys
from pathlib import Path

source, dest, names, start, end = sys.argv[1:]
start, end = int(start), int(end)
names = names.split(',')
channels, state, changes = {}, {}, []
for row in Path(source).open():
    line = row.strip()
    if line.startswith('$timescale'):
        assert line.split()[1] == '1ns'
    elif line.startswith('$var'):
        key, name = line.split()[3:5]
        if name in names:
            channels[key] = name
    elif line.startswith('#'):
        time = int(line[1:])
        if time > end:
            break
    elif line and line[0] in '01' and line[1:] in channels:
        name = channels[line[1:]]
        if time <= start:
            state[name] = line[0]
        else:
            changes.append((time-start, name, line[0]))
assert set(names) == set(state) and time >= end
with open(dest, 'x') as f:
    print('$timescale 1ns $end\n$scope module logic $end', file=f)
    keys = {n:chr(33+i) for i,n in enumerate(names)}
    for name,key in keys.items():
        print('$var wire 1',key,name,'$end',file=f)
    print('$upscope $end\n$enddefinitions $end\n#0',file=f)
    for name,key in keys.items():
        print(state[name]+key,file=f)
    for dt,name,value in changes:
        print('#'+str(dt),value+keys[name],sep='\n',file=f)
    print('#'+str(end-start),file=f)
