"""Use the last complete OS + TASK block. Times include IRQ and preemption unless explicitly deducted."""
import sys, json
from pathlib import Path
def collect(folder):
    path=Path(folder)
    for line in (path/'trace.uart').read_text().splitlines():
        l=line.split()
        if not l:continue
        if l[0]=='OS':
            elapsed,n,ticks,hi,switches,sched,free,minimum=map(int,l[1:])
            tasks=[]
        elif l[0]=='TASK':
            i,time,spare=map(int,l[1:]); assert len(tasks)==i
            tasks.append([time,spare,round(time*100/elapsed,4)])
            if i==5:
                idle=100*tasks[5][0]/elapsed
                result=dict(epoch_us=elapsed,ticks=n,tick_us=ticks,tick_peak=hi,switches=switches,scheduler_us=sched,heap_free=free,heap_min=minimum,
                      tasks=tasks,idle=round(idle,4),tick_pct=round(100*ticks/elapsed,4),switch_pct=round(100*sched/elapsed,4),
                      active=round(100-idle,4),tick_avg=round(ticks/n,3),switch_avg=round(sched/switches,3))
    (path/'kernel.json').write_text(json.dumps(result,indent=1))
    return result
def kernel_size(filename):
    names=['tasks','queue','list','port','portasm','heap_4']
    size={i:[0,0] for i in names}
    for l in Path(filename).read_text().split('Linker script and memory map')[-1].split('Cross Reference Table')[0].splitlines():
        t=l.split()
        if len(t)>=3 and t[-1].startswith('build/') and t[-2].startswith('0x') and t[-3].startswith('0x'):
            name=Path(t[-1]).stem
            if name in names:
                addr=int(t[-3],16)
                if 0x8000000<=addr<0x8008000:size[name][0]+=int(t[-2],16)
                if 0x20000000<=addr<0x20003000:size[name][1]+=int(t[-2],16)
    return size
if __name__=='__main__':
    for folder in sys.argv[1:]:
        print(Path(folder).name,kernel_size(folder) if folder.endswith('.map') else collect(folder))
