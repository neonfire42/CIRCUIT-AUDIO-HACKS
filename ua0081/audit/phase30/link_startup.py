from pathlib import Path
import sys, hashlib
root=Path(__file__).resolve().parent
w=Path(sys.argv[1]); sys.path[:0]=[str(w/'a37'),str(w/'a16')]
import packed,mixer_in
stock=(w/'probe/base.bin').read_bytes()[0x1f6:0x1f6+3*0x2a5e]
assert hashlib.sha256(stock).hexdigest()=='b6bae7da85664372bb07e1499063aacfd695b0049cfa2e5eedc34353099e5855'
slots=[0x3400+i*44 for i in range(23)]+[0x3d90+i*44 for i in range(3)]
cap=packed.generate(slots); pb=mixer_in.emit(); base=0x34d7
candidate=(root.parent/'phase26/candidate.u24be').read_bytes()
assert len(candidate)==1038*3
assert packed.BASE+len(cap)<=mixer_in.BASE and mixer_in.BASE+len(pb)==base
p=bytearray(stock)
def enc(words):return b''.join(x.to_bytes(3,'big') for x in words)
def append(addr,blob):
 assert len(p)<=addr*3
 p.extend(bytes(addr*3-len(p)));p.extend(blob)
append(packed.BASE,enc(cap));append(mixer_in.BASE,enc(pb));append(base,candidate)
shim=len(p)//3
# All instruction forms directly observed in stock disassembly. Interrupts masked at P:0109.
words=[0x4c7000,0x2000,0x240000]
asm=['move x0,y:$2000','move #$00,x0']
for addr in range(0x3e46,0x3e90):
 words.extend([0x447000,addr]);asm.append(f'move x0,x:${addr:04x}')
words.extend([0x4cf000,0x2000,0x0af080,0x25db]);asm+=['move y:$2000,x0','jmp >$25db']
append(shim,enc(words));assert len(p)//3<=0x4000
for addr,old,target in [(0x274,'61f400002e10',packed.BASE),(mixer_in.HOOK,'6df000000ffd',mixer_in.BASE),(0x44,'0bf080000156',base),(0x10f,'0bf0800025db',shim)]:
 assert p[addr*3:addr*3+6]==bytes.fromhex(old)
 p[addr*3:addr*3+6]=enc([0x0bf080,target]);print(f'P:{addr:04x} -> JSR P:{target:04x}')
changed=[i for i in range(0x2a5e) if p[i*3:i*3+3]!=stock[i*3:i*3+3]]
assert set(changed)=={0x45,0x110,0x23c,0x23d,0x274,0x275}
(root/'startup.asm').write_text('\n'.join(asm)+'\n')
(root/'UNSAFE-startup-preview.u24be').write_bytes(p)
print(f'Startup shim P:{shim:04x}, {len(words)} words; clears 74 X words; total {len(p)//3}; remaining {0x4000-len(p)//3}')
print('SHA256',hashlib.sha256(p).hexdigest())
print('OFFLINE ONLY: assumes session RAM and scratch accessible before peripheral initialization; no hardware or independent instruction validation.')
