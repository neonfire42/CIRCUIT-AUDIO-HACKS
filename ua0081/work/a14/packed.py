"""Pack a stereo PCM16 block into 43 DSP words in 24-bit arithmetic mode."""
from capture import BASE,MIX,SAVE,NEXT,OVERRUN,READY,SLOT
READY=tuple(range(0x3d83,0x3d87))
SLOT=tuple(0x3d90+64*i for i in range(4))
TEMP=0x3d87
SAVE_A1=0x3d88
RUN=0x3d89
IDLE=0x3d8a
SAVE_SR=0x3d8b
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
    def read_a1(addr):emit(0x54f000,addr)
    def write_a1(addr):emit(0x547000,addr)
    def right(n):emit(0xc1ec0+2*n)
    def left(n):emit(0xc1e80+2*n)
    def merge(addr):
        emit(0x44f000,TEMP,0,0x200042)  # MOVE X:TEMP,X0; OR X0,A
        write_a1(addr)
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
    # Publish the arithmetic mode before setting IDLE. The ARM worker must
    # read this snapshot before it can request a packed block.
    emit(0x057039,SAVE_SR)
    setx(IDLE,1);emit(0xaf080,'exit')
    mark('enabled');setx(IDLE,0)
    emit(0x44f000,NEXT,0,0xac421,'upper',0xac420,'slot1',0xaf080,'slot0')
    mark('upper');emit(0xac420,'slot3',0xaf080,'slot2')
    for i in range(4):
        mark('slot'+str(i));test(READY[i],'busy')
        # Preserve A1 and SR across the logical operations. Using A1 for the
        # X moves avoids scaling, saturation and changes to A2 or A0.
        emit(0x057039,SAVE_SR)  # MOVEC SR,X:abs
        write_a1(SAVE_A1)
        for k in range(21):
            src=MIX+3*k;dst=SLOT[i]+2*k
            read_a1(src+1);right(16);write_a1(TEMP)
            read_a1(src);right(8);left(8);merge(dst)
            read_a1(src+2);right(8);write_a1(TEMP)
            read_a1(src+1);right(8);left(16);merge(dst+1)
        read_a1(MIX+63);right(8);left(8);write_a1(SLOT[i]+42)
        read_a1(SAVE_A1)
        emit(0x05f039,SAVE_SR,0,0)  # MOVEC X:abs,SR, then pipeline delay
        setx(READY[i],1);setx(NEXT,(i+1)%4);emit(0xaf080,'exit')
    mark('busy');setx(OVERRUN,1)
    mark('exit');emit(0x44f000,SAVE);mark('resume');emit(0x61f400,MIX,12)
    for pos,label in refs:code[pos]=labels[label]
    assert BASE+len(code)<=0x4000
    return code
