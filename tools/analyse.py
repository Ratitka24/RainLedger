"""Recompute time, response and journal results from one RainLedger Wokwi directory."""
import json,sys,statistics,struct,zlib,bisect,hashlib
from pathlib import Path
def dist(seq):
    if not seq:return []
    v=sorted(seq)
    return [len(v),round(v[0],3),round(statistics.mean(v),3),round(v[-1],3),round(v[int(.99*(len(v)-1))],3)]
def analyse(p):
    signals={}
    for l in (p/'wokwi.vcd').open():
        if l.startswith('$var'):
            k,n=l.split()[3:5]
            signals[k]=(n,[])
        elif l.startswith('#'):t=int(l[1:])/1000
        elif l[0] in '01':signals[l[1:].strip()][1].append((t,int(l[0])))
    s=dict(signals.values())
    up=lambda key:[x for x,b in s[key] if b and x>1000]
    def spans(key):
        return [(x,y) for (x,a),(y,b) in zip(s[key],s[key][1:]) if a and not b]
    ds=spans('DUMP')
    def interval(v):
        return [b-a for a,b in zip(v,v[1:])]
    adc=up('ADC')
    act=[x for x,b in s['LED'] if x>1800000]
    pressed=[x for x,b in s['TIP'] if not b and x>1800000]
    latency=[next((y-x for y in act if x<y<x+300000),None) for x in pressed]
    overlap=[dt for x,dt in zip(pressed,latency) if dt and any(a<x<b for a,b in ds)]
    tx=[x for x,b in s['TX'] if not b]
    rx=[]
    for x,b in s['RX']:
        if x>1500000 and not b and (not rx or x-rx[-1]>83):rx.append(x)
    ans=[]
    for x in up('ANSWER'):
        i=bisect.bisect_right(rx,x)
        j=bisect.bisect_left(tx,x)
        if i and j<len(tx):ans.append(tx[j]-rx[i-1])
    result=dict(duration=t/1000,inputs=len(pressed),led=len(act),lat=dist([x for x in latency if x]),during=dist(overlap),
      adc=dist(interval([x for x in adc if x>1800000])),startup=adc[:2],writes=dist([y-x for x,y in spans('WRITE')]),
      dump=dist([y-x for x,y in ds]),rx=len(rx),answer_nearest=dist(ans),first=pressed[:2],light=act[:2],spans=ds[:2])
    lines=(p/'trace.uart').read_text(errors='replace').splitlines()
    result['banner']=lines[0]
    result['firmware']=hashlib.sha256((p/'firmware.elf').read_bytes()).hexdigest()
    data={};metrics={}
    for line in lines:
        try:
            k,*v=line.split()
            v=list(map(int,v))
            if k=='M' and len(v)==7:metrics[v[0]]=v[1:]
            data.setdefault(k,[]).append(v)
        except ValueError: pass
    for k in ['I','BOOT','B','X','H','G','C','W','A','T','E','Q','R','OS','TASK','SW']:
        rows=data.get(k,[])
        if rows: result[k]=[len(rows),rows[0],rows[-1]]
    result['responses']=dist([r[1] for r in data.get('Q',[])])
    result['tip_log']=dist([r[-1] for r in data.get('T',[])])
    for k in ['G','C','W']:
        result[k+'late']=dist([r[-1] for r in data.get(k,[])])
    result['metrics']=metrics
    if 7 in metrics and metrics[7][2]:
        result['work_pct']=round(100*sum(metrics[i][2] for i in range(7))/metrics[7][2],4)
    result['badrows']=[]
    events={};seq=0
    for ms,index,n,price,total,peak,us in data.get('T',[]):
        if index!=seq:
            seq=index;start=ms;amount=0;windows={};count=0
        amount+=price;count+=1;w=(ms-start)//2000
        windows[w]=windows.get(w,0)+price
        if total!=amount or n!=count or peak!=18*max(windows.values()):result['badrows'].append(ms)
        events[index]=(n,total,peak)
    if (p/'rain.img').exists():
        d=(p/'rain.img').read_bytes()
        valid={}
        for i in range(33):
            a=d[(64+i)*512:(65+i)*512]
            if zlib.crc32(a[:508])==int.from_bytes(a[508:],'little'):
                magic,index,st,last,n,total,peak,pa,dc=struct.unpack('<9I',a[:36])
                if magic==0x5241494e and index%33==i:valid[index]=(n,total,peak)
        result['card']=sorted(valid)
        result['wrong']=[i for i in valid if i in events and events[i]!=valid[i]]
    return result
if __name__=='__main__':
    for folder in sys.argv[1:]:
        p=Path(folder)
        r=analyse(p)
        (p/'metrics.json').write_text(json.dumps(r,indent=1))
        print(p.name,{k:r[k] for k in ['duration','inputs','led','during','adc','responses','X','badrows','wrong'] if k in r})
