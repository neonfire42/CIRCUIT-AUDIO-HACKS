"""Candidate DSP56300 capture routine. Requires dead CCR, normal scaling."""
from capture import BASE,MIX,SAVE,NEXT,OVERRUN,READY,SLOT
TEMP=0x3d87
READY=tuple(range(0x3d83,0x3d87))
SLOT=tuple(0x3d90+64*i for i in range(4))
RUN=0x3d89
IDLE=0x3d8a
def generate():
    code=[];labels={};refs=[]
    def emit(*args):
        for x in args:
            if isinstance(x,str):refs.append((len(code),x));x=0
            code.append(x)
    def mark(key):labels[key]=BASE+len(code)
    def save(addr):emit(0x547000,addr)
    def read(addr):emit(0x54f000,addr)
    def right(n):emit(0xc1ec0+2*n)
    def left(n):emit(0xc1e80+2*n)
    def test(addr,key):emit(0x44f000,addr,0,0xac420,key)
    def setx(addr,value):emit(0x44f400,value,0x447000,addr)
    def merge(addr):emit(0x44f000,TEMP,0,0x200042);save(addr)
    emit(0x447000,SAVE);save(TEMP+1)
    test(RUN,'enabled')
    for addr in (*READY,NEXT,OVERRUN):setx(addr,0)
    setx(IDLE,1);emit(0xaf080,'exit')
    mark('enabled');setx(IDLE,0)
    emit(0x44f000,NEXT,0,0xac421,'upper',0xac420,'slot1',0xaf080,'slot0')
    mark('upper');emit(0xac420,'slot3',0xaf080,'slot2')
    for i in range(4):
        mark('slot'+str(i));test(READY[i],'busy')
        for k in range(21):
            src=MIX+3*k;dst=SLOT[i]+2*k
            read(src+1);right(16);save(TEMP)
            read(src);right(8);left(8);merge(dst)
            read(src+2);right(8);save(TEMP)
            read(src+1);right(8);left(16);merge(dst+1)
        read(MIX+63);right(8);left(8);save(SLOT[i]+42)
        setx(READY[i],1);setx(NEXT,(i+1)%4);emit(0xaf080,'exit')
    mark('busy');setx(OVERRUN,1)
    mark('exit');read(TEMP+1);emit(0x44f000,SAVE,0x61f400,MIX,12)
    for pos,label in refs:code[pos]=labels[label]
    assert BASE+len(code)<=0x4000
    return code
