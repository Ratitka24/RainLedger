"""One uninterrupted series. Cross-check serial heartbeats, independent edge capture and physical image."""
import sys,json
from pathlib import Path
from analyse import analyse
p=Path(sys.argv[1]);deadline=int(sys.argv[2])
out=p/(p.name+'.result.json');v=json.loads(out.read_text())
a=analyse(p)
(p/'metrics.json').write_text(json.dumps(a,indent=1))
def lines(src):
    return [list(map(int,r.split()[1:])) for r in (p/src).read_text(errors='replace').splitlines() if r.startswith('H ')]
b=lines('trace.uart');live=lines('live.uart')
checks={
    'collector':v['valid'],
    'identity':a['firmware']==v['elf'],
    'one_boot':a['BOOT'][0]==1,
    'span':v['elapsed']>=deadline,
    'sequence':len(b)>=deadline//5000 and all(x[0]==i for i,x in enumerate(b,1)),
    'uart_crosscheck':b==live,
    'no_io_losses':all(x[6:9]==[0,0,0] for x in b),
    'retention':len(a['card'])>=32 and a['card'][-32:]==list(range(b[-1][4]-31,b[-1][4]+1)),
    'tips':a['led']==a['inputs']==a['T'][0] and not a['badrows'],
    'writes':a['C'][0]==a['W'][0]==b[-1][4]-32 and not a['wrong'],
    'timeline':a['duration']+50>=b[-1][1] and b[-1][2]-b[0][2]>=deadline*1000-200000,
    'status':a['X'][-1][3:]==[0]*7,
}
v.update(checks=checks,valid=all(checks.values()),stack=sorted(set(x[5] for x in b)),interval_ms=[b[0][1],b[-1][1]])
out.write_text(json.dumps(v,indent=1));print(p.name,checks,v['interval_ms'])
if not v['valid']:sys.exit(1)
