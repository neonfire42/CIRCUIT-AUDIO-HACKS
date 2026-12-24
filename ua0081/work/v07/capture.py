"""DSP56300 instruction emitter and restricted model. No device access."""
from pathlib import Path
# Provisional addresses in synthetic memory. No patch or call site installed.
BASE=0x3000
MIX=0x2e10
SAVE,NEXT,OVERRUN=0x3d80,0x3d81,0x3d82
READY=(0x3d83,0x3d84)
SLOT=(0x3d90,0x3dd0)
def assemble():
    words=[];labels={};fix=[]
    def mark(name): labels[name]=BASE+len(words)
    def emit(op,arg=None):
        words.append(op)
        if arg is not None:
            if isinstance(arg,str):fix.append((len(words),arg));arg=0
            words.append(arg)
    def load(x):emit(0x44f000,x)
    def store(x):emit(0x447000,x)
    def put(x,val):emit(0x44f400,val);store(x)
    def branch(target):emit(0x0ac420,target) # JSET #0,X0,target
    def jump(target):emit(0x0af080,target)
    store(SAVE)
    load(NEXT);emit(0);branch('second')
    for i in range(2):
        if i:mark('second')
        load(READY[i]);emit(0);branch('busy')
        for k in range(64):
            load(MIX+k);store(SLOT[i]+k)
        put(READY[i],1);put(NEXT,1-i);jump('done')
    mark('busy');put(OVERRUN,1)
    mark('done');load(SAVE);emit(0);emit(12)
    for n,name in fix:words[n]=labels[name]
    return words

def execute(code,x,x0):
    pc=BASE
    for _ in range(200):
        op=code[pc-BASE];pc+=1
        if op==12:return x0
        if op==0:continue
        arg=code[pc-BASE];pc+=1
        if op==0x44f000:x0=x[arg]
        elif op==0x447000:x[arg]=x0
        elif op==0x44f400:x0=arg
        elif op==0x0af080:pc=arg
        elif op==0x0ac420:
            if x0&1:pc=arg
        else:raise ValueError(hex(op))
    raise RuntimeError('missing return')

def test():
    code=assemble()
    x={NEXT:0,OVERRUN:0,READY[0]:0,READY[1]:0}
    queue=[];drops=0;read=0
    for block in range(10000):
        frame=[(block*64+k)*31337&0xffffff for k in range(64)]
        x.update({MIX+k:v for k,v in enumerate(frame)})
        saved=block^0x123456
        assert execute(code,x,saved)==saved
        assert [x[MIX+k] for k in range(64)]==frame
        if len(queue)==2:
            drops+=1;assert x[OVERRUN]==1
        else:queue.append(frame)
        for j,f in enumerate(queue):
            idx=read^j
            assert x[READY[idx]]==1
            assert [x[SLOT[idx]+k] for k in range(64)]==f
        if block%19 not in (4,5,6):
            queue.pop(0);x[READY[read]]=0;read^=1
    assert drops and x[OVERRUN]
    print(len(code),'program words;',drops,'intentional drops; no unread slot overwritten')
    return code
if __name__=='__main__':
    import sys
    code=test()
    if len(sys.argv)>1:
        Path(sys.argv[1]).write_text(''.join(f'{BASE+i:04x} {w:06x}\n' for i,w in enumerate(code)))
