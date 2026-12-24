"""Reproduce retained-DSP-state cases against the exact A2 SysEx."""
import sys,hashlib
from pathlib import Path
from decode import decode,run
from packed import RUN,IDLE,TOKEN,READY,SLOT,BASE,MIX,NEXT,OVERRUN
sys.path.insert(0,'../live/clock')
from build import unpack
packet=Path('../../outputs/Tracks4486-Audio-A2/Tracks4486-Audio-A2-EXPERIMENTAL.syx').read_bytes()
assert hashlib.sha256(packet).hexdigest()=='8e760fa08385b99af482885fe505fe10bbde8ee64b908dbdbf5ccec99e8909ac'
b=unpack(packet)
stock=unpack(Path('../live/clock/Tracks4486-Stock.syx').read_bytes())
assert stock==Path('../probe/base.bin').read_bytes() and stock[:496]==b[:496]
p=0x4cde0
words=int.from_bytes(b[p:p+3],'big')
d=b[p+6+3*BASE:p+6+3*words]
ins=decode([int.from_bytes(d[i:i+3],'big') for i in range(0,len(d),3)],BASE)
print('Checked A2 digest, payload CRC, initial vectors, stock recovery file and DSP code')
for v in [0, TOKEN, TOKEN|1, TOKEN|0x10000]:
 m={i:0 for i in range(0x3d80,0x3e90)}
 m.update({MIX+i:i+1 for i in range(64)})
 m[RUN]=v
 before=m.copy()
 run(ins,m)
 changed=[k for k in m if m[k]!=before[k]]
 print(hex(v),'pre-authorization changes',len(changed),'first',list(map(hex,changed[:4])))
 assert bool(changed)==bool(v)
