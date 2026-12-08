"""Identify five-second load steps by command arrival, not by response completion."""
from pathlib import Path
import sys
for directory in sys.argv[1:]:
    p=Path(directory)
    lines=(p/'trace.uart').read_text().splitlines()
    q=[list(map(int,r.split()[1:3])) for r in lines if r.startswith('Q ')]
    if p.name=='ramp':
        for i,interval in enumerate((200,100,50,25,12,6)):
            delays=[us for ms,us in q if 2000+i*5000<=ms-us/1000+3<7000+i*5000]
            print(interval,len(delays),max(delays,default=0))
    if p.name=='S3':
        times=[];t=0
        for line in (p/'wokwi.vcd').open():
            if line.startswith('#'):t=int(line[1:])*1e-6
            if line.startswith('0(') and t>1500 and (not times or t-times[-1]>0.083):times.append(t)
        want=sorted([x for i in range(41) for x in [5000*i+2000]+[5000*i+2010+j*200 for j in range(11)]]+[5000,180000,204000]+list(range(10000,205000,30000)))
        print('RX',len(times),'expected',len(want),'Q',len(q),'max clock deviation ms',max(abs(t-w) for t,w in zip(times,want)))
        if len(times)!=len(want) or any(abs(t-w)>.1 for t,w in zip(times,want)):print('Input mismatch')
