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
 subprocess.run(['clang','-target','arm-none-eabi','-c','-x','assembler','-','-o',obj],input=globals().get('assembly',Path('observe2.s').read_bytes()),check=True)
 raw=obj.read_bytes()
 t=struct.unpack_from('<I',raw,32)[0]
 sections=[struct.unpack_from('<10I',raw,t+40*i) for i in range(struct.unpack_from('<H',raw,48)[0])]
 check(not any(s[1] in (4,9) and s[5] for s in sections))
 [sec]=[s for s in sections if s[2]&4]
 code=raw[sec[4]:sec[4]+sec[5]]
image=bytearray(b)
check(image[0xeb94:0xeb98]==bytes.fromhex('00f05ef8'))
delta=len(image)-0xeb98
check(0<delta<0x400000 and not len(image)%4)
struct.pack_into('<HH',image,0xeb94,0xf000|(delta>>12),0xf800|((delta>>1)&2047))
image+=code
check(image[:0xeb94]==b[:0xeb94] and image[0xeb98:len(b)]==b[0xeb98:])
check(len(image)<=0x70000)
packet=syx(image)
check(unpack(packet)==image)
print('Diagnostic payload',len(code),'bytes. In-memory update round trip OK.',sha(packet))
first,second=struct.unpack_from('<HH',unpack(packet),0xeb94)
check(0xeb98+((first&1023)<<12)+((second&2047)<<1)==len(b))
check(image[0xee18:0xee31]==b[0xee18:0xee31])
check(code.count(bytes.fromhex('f07d4342500201f7'))==1)
if __name__=='__main__':
 Path('RAM-v2.offline.syx').write_bytes(packet)
 Path('Ping-v2.syx').write_bytes(bytes.fromhex('f07d434150f7'))
 Path('Snapshot-v2.syx').write_bytes(bytes.fromhex('f07d43414df7'))
