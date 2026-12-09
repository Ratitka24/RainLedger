"""Recover comparable serial and scheduler counters in the same measurement windows."""
from pathlib import Path
import json,sys
from analyse import analyse
from rtos_metrics import collect
from reply import measure
for base in sys.argv[1:]:
    path=Path(base)
    m=analyse(path)
    if path.name in ('S2','S3','tick100'):m['wire']=measure(path)
    if 'RTOS' in m['banner']:
        k=collect(path)
        m['rtos']=k
        t=k['epoch_us']
        m['work_pct']=round(sum(x[0] for x in k['tasks'][:5])*100/t,4)
        m['service_pct']=round(sum(m['metrics'][i][2] for i in range(7))*100/t,4)
        m['overhead_pct']=round((k['tick_us']+k['scheduler_us'])*100/t,4)
    rows=[r.split() for r in (path/'trace.uart').read_text().splitlines() if r.startswith('A ')]
    if path.name in ('S3','tick100'):
        m['dial_delta']=[int(r[1])-i*5000 for i,r in enumerate(rows)]
    print(path.name,m.get('wire'),m.get('work_pct'),m.get('overhead_pct'),m['adc'])
    (path/'metrics.json').write_text(json.dumps(m,indent=1))
