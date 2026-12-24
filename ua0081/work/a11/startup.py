"""Offline model of the build 4486 startup data expansion."""
import struct,sys
from pathlib import Path
def unpack(b):
    off=0x4b7c8
    delta,n,dest=struct.unpack_from('<III',b,off)
    if (delta,n,dest)!=(0xbfc,0x142c,0x20000000): raise ValueError('table')
    i=off+delta
    end=i+n//2
    out=bytearray()
    def get():
        nonlocal i
        if i>=end:raise ValueError('truncated')
        i+=1
        return b[i-1]
    while i<end:
        t=get()
        literals=(t&3 or get()+3)-1
        match=t>>4
        if match==15:match+=get()
        for _ in range(literals):out.append(get())
        if match:
            lo=get()
            hi=t>>2&3
            if hi==3:hi=get()
            dist=lo+256*hi
            if not 0<dist<=len(out):raise ValueError((dist,i,len(out)))
            for _ in range(match+2):out.append(out[-dist])
    return out
if __name__=='__main__':
    data=unpack(Path(sys.argv[1]).read_bytes())
    print(hex(len(data)),data[0x2b40:0x2b4c].hex())
