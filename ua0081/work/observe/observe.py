"""Assemble a non-audio USB diagnostic in memory only."""
from pathlib import Path
import tempfile,subprocess,struct,hashlib,sys
sys.path.insert(0,str(Path('../live/clock').resolve()))
from build import check,sha,syx,unpack
b=Path('../probe/base.bin').read_bytes()
check(sha(b)=='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da')
check(syx(b)==Path('../live/clock/Tracks4486-Stock.syx').read_bytes())
with tempfile.TemporaryDirectory() as d:
 obj=Path(d)/'observe.o'
 subprocess.run(['clang','-target','arm-none-eabi','-c','observe.s','-o',obj],check=True)
 raw=obj.read_bytes()
 t=struct.unpack_from('<I',raw,32)[0]
 sections=[struct.unpack_from('<10I',raw,t+40*i) for i in range(struct.unpack_from('<H',raw,48)[0])]
 check(not any(s[1] in (4,9) and s[5] for s in sections))
 [sec]=[s for s in sections if s[2]&4]
 code=raw[sec[4]:sec[4]+sec[5]]
image=bytearray(b)
check(image[0xeb30:0xeb34]==bytes.fromhex('2de9f041'))
delta=len(image)-0xeb34
check(0<delta<0x400000 and not len(image)%4)
struct.pack_into('<HH',image,0xeb30,0xf000|(delta>>12),0xb800|((delta>>1)&2047))
image+=code
check(image[:0xeb30]==b[:0xeb30] and image[0xeb34:len(b)]==b[0xeb34:])
check(len(image)<=0x70000)
packet=syx(image)
check(unpack(packet)==image)
print('Diagnostic payload',len(code),'bytes. In-memory update round trip OK.',sha(packet))
