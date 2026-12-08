"""Streaming 115200 baud 8N1 from TX changes. Avoid expanding an hour to billions of samples."""
import sys
bit=1e9/115200
key=None;level=0;start=None;frames=errors=0
with open(sys.argv[2],'xb') as dst:
    for row in open(sys.argv[1]):
        if row.startswith('$var') and row.split()[4]=='TX':key=row.split()[3]
        elif row.startswith('#'):time=int(row[1:])
        elif row[0] in '01' and row[1:].strip()==key:
            state=int(row[0])
            while start is not None and time>=start+(pos+1.5)*bit:
                if pos==8:
                    if level:dst.write(bytes([byte]));frames+=1
                    else:errors+=1
                    start=None
                else:
                    byte|=level<<pos;pos+=1
            if level and not state and start is None:start=time;pos=byte=0
            level=state
    if start is not None and time>=start+9.5*bit and level:
        while pos<8:byte|=1<<pos;pos+=1
        dst.write(bytes([byte]));frames+=1
print('frames' ,frames,'bad stop',errors)
