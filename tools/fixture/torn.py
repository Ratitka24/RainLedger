"""Make a reproducible interrupted write from real sector 64 (sequence 33)."""
import struct,sys,zlib
from pathlib import Path
image=bytearray(Path(sys.argv[1]).read_bytes())
s=64*512
assert struct.unpack_from('<I',image,s+4)[0]==33
assert zlib.crc32(image[s:s+508])==struct.unpack_from('<I',image,s+508)[0]
image[s+23:s+512]=bytes(512-23)
with open(sys.argv[2],'xb') as f:f.write(image)
