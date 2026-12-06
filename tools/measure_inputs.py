"""Times from unscaled nanosecond Wokwi events, including both LED edges."""
import sys,statistics
for name in sys.argv[1:]:
    names={};signals={}
    for row in open(name):
        if row.startswith('$var'):
            key,pin=row.split()[3:5]
            names[key]=pin
            signals[pin]=[]
        if row.startswith('#'): t=int(row[1:])/1e6
        if row[0] in '01': signals[names[row[1:].strip()]].append((t,int(row[0])))
    print(name,t,'ms')
    def stats(values):
        print(len(values),*(round(v,6) for v in (min(values),statistics.mean(values),max(values))))
    adc=[x for x,y in signals['ADC'] if y]
    stats([b-a for a,b in zip(adc,adc[1:])])
    print(adc[:6],signals['TX'][:6])
    events=[x for x,y in signals['TIP'] if x>399 and not y][2::3]
    led=[x for x,y in signals['LED'] if x>300]
    if led:
        stats([a-b for a,b in zip(led,events)])
        print(len(events),len(led),list(zip(events,led))[:3])
    print('req', [x for x,y in signals['REQ'] if y][:7])
    print('scl',[x for x,y in signals['SCL'] if y and 7.5<x<10.04][:4])
