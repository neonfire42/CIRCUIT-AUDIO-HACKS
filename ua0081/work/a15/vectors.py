from packed import generate,READY,SLOT,IDLE,RUN,TOKEN,LATCH,SAVE_SR
from capture import BASE,MIX,NEXT,OVERRUN,assemble
from decode import decode,run
import sys
decode(assemble(),BASE)
code=generate()
ins=decode(code,BASE)
for op,_ in ins.values():
    assert op[0] in ('load','store','imm','jmp','bit','clear','nop','ret','pread','pwrite','shl','shr','or')
    if op[0]=='store':assert op[1] in (4,12,57)
    if op[0]=='load':assert op[1] in (4,12,17,57)
    if op[0] in ('bit','clear'):assert op[1] in (4,17)
    if op[0]=='imm':assert op[1] in (4,17)
for retained in [*range(65536), *(1<<bit for bit in range(16,24))]:
    pm={LATCH:0}
    m={RUN:retained}
    run(ins,m,pm)
    assert m=={RUN:retained} and pm[LATCH]==int(retained==0)
pm={LATCH:0}
run(ins,{RUN:0},pm)
assert pm[LATCH]==1
for invalid in [0,1,65535]+[TOKEN^(1<<n) for n in range(1,24)]:
    m={RUN:invalid}
    run(ins,m,pm)
    assert m=={RUN:invalid}
m={RUN:TOKEN}
run(ins,m,pm)
assert m[IDLE]==1 and m[SAVE_SR]==0x50a17b and not any(m[a] for a in READY)
m[RUN]=TOKEN+1
with open(sys.argv[1],'wb') as out:
    for i in range(1024):
        s=i%4
        samples=[(((64*i+j)*31337&65535)<<8)|((j*17+i)&255) for j in range(64)]
        m.update({MIX+j:v for j,v in enumerate(samples)})
        run(ins,m,pm,a1=(i*35861)&0xffffff,sr=(i*18627)&0xfdffff)
        assert m[READY[s]] and m[NEXT]==(s+1)%4 and not m[IDLE]
        wire=b''.join(m[SLOT[s]+j].to_bytes(3,'big') for j in range(43))
        assert wire==b''.join((v>>8).to_bytes(2,'big') for v in samples)+b'\0'
        assert all(SLOT[s]+j not in m for j in range(43,64))
        assert all(m[MIX+j]==v for j,v in enumerate(samples))
        out.write(wire)
        if i==3:
            old=m.copy();run(ins,m,pm)
            assert m[OVERRUN] and all(m[k]==v for k,v in old.items() if k!=OVERRUN)
            for a in READY:m[a]=0
        if i>=4:m[READY[s]]=0
print(len(code),'DSP words;',len(ins),'instructions decoded; all 65536 PCM16 values passed')

m[RUN]=TOKEN;run(ins,m,pm);assert m[IDLE] and not m[OVERRUN] and not m[NEXT]
