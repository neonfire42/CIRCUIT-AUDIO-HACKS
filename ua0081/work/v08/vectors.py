from packed import generate
from capture import BASE,MIX,READY,NEXT,OVERRUN,SLOT,assemble
from decode import decode,run
import sys
decode(assemble(),BASE)
code=generate()
ins=decode(code,BASE)
m={NEXT:0,OVERRUN:0,READY[0]:0,READY[1]:0}
with open(sys.argv[1],'wb') as out:
    for i in range(1024):
        s=i%2
        samples=[(((64*i+j)*31337&65535)<<8)|((j*17+i)&255) for j in range(64)]
        m.update({MIX+j:v for j,v in enumerate(samples)})
        run(ins,m)
        assert m[READY[s]] and m[NEXT]==1-s
        wire=b''.join(m[SLOT[s]+j].to_bytes(3,'big') for j in range(43))
        assert wire==b''.join((v>>8).to_bytes(2,'big') for v in samples)+bytes(1)
        out.write(wire)
        if i==1:
            old=m.copy();run(ins,m)
            assert m[OVERRUN] and all(m[k]==v for k,v in old.items() if k!=OVERRUN)
            m[READY[0]]=0
        if i:m[READY[s]]=0
print(len(code),'DSP words;',len(ins),'instructions decoded; all 65536 PCM16 values passed')
