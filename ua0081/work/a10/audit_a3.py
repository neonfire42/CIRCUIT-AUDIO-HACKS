"""Reproduce retained-DSP-state cases against the exact A2 SysEx."""
import sys,hashlib
from pathlib import Path
from decode import decode,run
from packed import RUN,IDLE,TOKEN,READY,SLOT,BASE,MIX,NEXT,OVERRUN
sys.path.insert(0,'../live/clock')
from build import unpack
packet=Path('../../outputs/Tracks4486-Audio-A3/Tracks4486-Audio-A3-EXPERIMENTAL.syx').read_bytes()
assert hashlib.sha256(packet).hexdigest()=='e8947e90cb87b78df28d89142ed33bfad1c95b77d0ab42fa24fe4a8945ff47e3'
b=unpack(packet)
stock=unpack(Path('../live/clock/Tracks4486-Stock.syx').read_bytes())
assert stock==Path('../probe/base.bin').read_bytes() and stock[:496]==b[:496]
p=0x4cde0
words=int.from_bytes(b[p:p+3],'big')
d=b[p+6+3*BASE:p+6+3*words]
ins=decode([int.from_bytes(d[i:i+3],'big') for i in range(0,len(d),3)],BASE)
print('Checked A3 digest, payload CRC, initial vectors, stock recovery file and DSP code')
from packed import LATCH
initial=int.from_bytes(b[p+6+3*LATCH:p+9+3*LATCH],'big')
assert initial==0
for v in [*range(65536),TOKEN|0x10000,TOKEN|0xff0001]:
 pm={LATCH:initial}
 m={RUN:v}
 run(ins,m,pm)
 assert m=={RUN:v}
 assert pm[LATCH]==int(v==0)
pm={LATCH:initial}
m={RUN:0}
run(ins,m,pm)
m[RUN]=TOKEN
run(ins,m,pm)
assert m[IDLE]==1
m[RUN]=TOKEN+1
m.update({MIX+i:i+1 for i in range(64)})
run(ins,m,pm)
assert all(m[SLOT[0]+i]==i+1 for i in range(64))
print('Packaged A3 retained-state and idle-to-stream checks passed')
