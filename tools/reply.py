"""Pair wire start bits of '?' and line-initial 'Q' by ordinal for lossless schedules only."""
import sys
from pathlib import Path
from analyse import dist
def frames(edges):
    value=1;start=None;bit=1e6/115200
    for t,new in edges+[(edges[-1][0]+100,1)]:
        while start is not None and t>=start+(i+1.5)*bit:
            if i==8:
                assert value, (t,'stop')
                yield start,byte
                start=None
            else:
                byte|=value<<i;i+=1
        if start is None and value and not new and t>1800000:start=t;i=byte=0
        value=new
def measure(p):
    s={'TX':[],'RX':[]};names={}
    for row in (p/'wokwi.vcd').open():
        if row.startswith('$var'):
            k,name=row.split()[3:5]
            if name in s:names[k]=name
        elif row.startswith('#'):t=int(row[1:])/1000
        elif row[0] in '01' and row[1] in names:s[names[row[1]]].append((t,int(row[0])))
    ask=[t for t,x in frames(s['RX']) if x==63]
    answers=[];newline=True
    for t,x in frames(s['TX']):
        if x==81 and newline:answers.append(t)
        newline=x==10
    if len(ask)!=len(answers):raise ValueError((len(ask),len(answers)))
    delay=[b-a for a,b in zip(ask,answers)]
    assert min(delay)>0
    return dist(delay)
if __name__=='__main__':
    for folder in sys.argv[1:]:print(folder,measure(Path(folder)))
