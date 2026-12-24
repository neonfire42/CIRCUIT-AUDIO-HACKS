from packed import generate,READY,SLOT,IDLE,RUN,TOKEN
from capture import BASE,MIX,NEXT,OVERRUN,assemble
from decode import decode,run
import sys
decode(assemble(),BASE)
code=generate()
ins=decode(code,BASE)
for op,_ in ins.values():
    assert op[0] in ('load','store','imm','jmp','bit','clear','nop','ret')
    if op[0]=='store':assert op[1]==4
    if op[0] in ('load','bit','clear'):assert op[1] in (4,17)
    if op[0]=='imm':assert op[1] in (4,17)
for invalid in [0,1,65535]+[TOKEN^(1<<n) for n in range(1,16)]:
    m={RUN:invalid}
    run(ins,m)
    assert m=={RUN:invalid}
m={RUN:TOKEN}
run(ins,m)
assert m[IDLE]==1 and not any(m[a] for a in READY)
m[RUN]=TOKEN+1
with open(sys.argv[1],'wb') as out:
    for i in range(1024):
        s=i%4
        samples=[(((64*i+j)*31337&65535)<<8)|((j*17+i)&255) for j in range(64)]
        m.update({MIX+j:v for j,v in enumerate(samples)})
        run(ins,m)
        assert m[READY[s]] and m[NEXT]==(s+1)%4 and not m[IDLE]
        wire=b''.join(m[SLOT[s]+j].to_bytes(3,'big') for j in range(64))
        assert wire==b''.join(v.to_bytes(3,'big') for v in samples)
        out.write(wire)
        if i==3:
            old=m.copy();run(ins,m)
            assert m[OVERRUN] and all(m[k]==v for k,v in old.items() if k!=OVERRUN)
            for a in READY:m[a]=0
        if i>=4:m[READY[s]]=0
print(len(code),'DSP words;',len(ins),'instructions decoded; all 65536 PCM16 values passed')

m[RUN]=TOKEN;run(ins,m);assert m[IDLE] and not m[OVERRUN] and not m[NEXT]
