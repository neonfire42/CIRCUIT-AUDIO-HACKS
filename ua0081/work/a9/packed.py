"""Direct DSP word copy. X0 saved and restored. No arithmetic instructions."""
from capture import BASE,MIX,SAVE,NEXT,OVERRUN,READY,SLOT
READY=tuple(range(0x3d83,0x3d87))
SLOT=tuple(0x3d90+64*i for i in range(4))
RUN=0x3d89
IDLE=0x3d8a
TOKEN=0x5a6c
LATCH=BASE-1
def generate():
    code=[];labels={};refs=[]
    def emit(*args):
        for x in args:
            if isinstance(x,str):refs.append((len(code),x));x=0
            code.append(x)
    def mark(key):labels[key]=BASE+len(code)
    def test(addr,key):emit(0x44f000,addr,0,0xac420,key)
    def setx(addr,value):emit(0x44f400,value,0x447000,addr)
    # R1 is overwritten at the displaced instruction. No data writes
    # until the controller requests an idle/stream cycle.
    # The loader supplies a fresh zero P word before this routine.
    # Require a zero command in this load before X writes are possible.
    emit(0x07f091,LATCH,0,0,0xad120,'armed')
    emit(0x61f000,RUN,0,0)
    for bit in range(24):
        emit(0xad120+bit,'resume')
    emit(0x61f400,1,0,0,0x077091,LATCH,0,0,0xaf080,'resume')
    mark('armed')
    emit(0x61f000,RUN,0,0)
    for bit in range(1,24):
        emit((0xad100 if TOKEN&(1<<bit) else 0xad120)+bit,'resume')
    emit(0x447000,SAVE)
    test(RUN,'enabled')
    for addr in (*READY,NEXT,OVERRUN):setx(addr,0)
    setx(IDLE,1);emit(0xaf080,'exit')
    mark('enabled');setx(IDLE,0)
    emit(0x44f000,NEXT,0,0xac421,'upper',0xac420,'slot1',0xaf080,'slot0')
    mark('upper');emit(0xac420,'slot3',0xaf080,'slot2')
    for i in range(4):
        mark('slot'+str(i));test(READY[i],'busy')
        for k in range(64):
            emit(0x44f000,MIX+k,0,0x447000,SLOT[i]+k)
        setx(READY[i],1);setx(NEXT,(i+1)%4);emit(0xaf080,'exit')
    mark('busy');setx(OVERRUN,1)
    mark('exit');emit(0x44f000,SAVE);mark('resume');emit(0x61f400,MIX,12)
    for pos,label in refs:code[pos]=labels[label]
    assert BASE+len(code)<=0x4000
    return code
