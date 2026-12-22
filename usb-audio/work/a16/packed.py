"""Pack a stereo PCM16 block into 43 DSP words in 24-bit arithmetic mode."""
from capture import BASE,MIX,SAVE,NEXT,OVERRUN,READY,SLOT
READY=tuple(range(0x3d83,0x3d87))
SLOT=tuple(0x3d90+64*i for i in range(4))
TEMP=0x3d87
SAVE_A1=0x3d88
RUN=0x3d89
IDLE=0x3d8a
SAVE_SR=0x3d8b
SAVE_M1=0x3d8c
TOKEN=0x5a6c
LATCH=BASE-1
PAYLOAD_WORDS=43


def generate(indexed_slots=None):
    # Indexed slots exist only in the offline model. Each supplies 43
    # contiguous payload words and one trailing ready flag.
    slots=SLOT if indexed_slots is None else tuple(indexed_slots)
    ready=READY if indexed_slots is None else tuple(s+PAYLOAD_WORDS for s in slots)
    if indexed_slots is not None:
        if (not 1<=len(slots)<=32 or any(s<MIX+64 or s+PAYLOAD_WORDS>0xffff for s in slots)
            or any(s<=SAVE_M1 and s+PAYLOAD_WORDS>=SAVE for s in slots)
            or any(b-a<=PAYLOAD_WORDS for a,b in zip(slots,slots[1:]))):
            raise ValueError('invalid or overlapping DSP slots')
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
    def merge(write_word,k):
        emit(0x44f000,TEMP,0,0x200042)  # MOVE X:TEMP,X0; OR X0,A
        write_word(k)
    def pack(write_word):
        for k in range(21):
            src=MIX+3*k;dst=2*k
            read_a1(src+1);right(16);write_a1(TEMP)
            read_a1(src);right(8);left(8);merge(write_word,dst)
            read_a1(src+2);right(8);write_a1(TEMP)
            read_a1(src+1);right(8);left(16);merge(write_word,dst+1)
        read_a1(MIX+63);right(8);left(8);write_word(42)
    def dispatch(first,bit):
        if bit<0:
            emit(0xaf080,'slot'+str(first) if first<len(slots) else 'busy')
            return
        upper=first+(1<<bit)
        label=f'upper_{first}_{bit}'
        emit(0xac420+bit,label)
        dispatch(first,bit-1)
        mark(label)
        dispatch(upper,bit-1)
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
    for addr in (*ready,NEXT,OVERRUN):setx(addr,0)
    # Publish the arithmetic mode before setting IDLE. The ARM worker must
    # read this snapshot before it can request a packed block.
    emit(0x057039,SAVE_SR)
    setx(IDLE,1);emit(0xaf080,'exit')
    mark('enabled');setx(IDLE,0)
    if indexed_slots is None:
        emit(0x44f000,NEXT,0,0xac421,'upper',0xac420,'slot1',0xaf080,'slot0')
        mark('upper');emit(0xac420,'slot3',0xaf080,'slot2')
    else:
        emit(0x44f000,NEXT,0)
        dispatch(0,(len(slots)-1).bit_length()-1)
    for i,slot in enumerate(slots):
        mark('slot'+str(i));test(ready[i],'busy')
        if indexed_slots is not None:
            # NEXT is private to the DSP. The ARM only sees the ready flag,
            # which is published after the shared body writes the payload.
            setx(NEXT,(i+1)%len(slots))
            emit(0x61f400,slot,0xaf080,'pack')
            continue
        # Preserve A1 and SR across the logical operations. Using A1 for the
        # X moves avoids scaling, saturation and changes to A2 or A0.
        emit(0x057039,SAVE_SR)  # MOVEC SR,X:abs
        write_a1(SAVE_A1)
        pack(lambda k:write_a1(slot+k))
        read_a1(SAVE_A1)
        emit(0x05f039,SAVE_SR,0,0)  # MOVEC X:abs,SR, then pipeline delay
        setx(ready[i],1);setx(NEXT,(i+1)%len(slots));emit(0xaf080,'exit')
    if indexed_slots is not None:
        mark('pack')
        emit(0x057039,SAVE_SR,0x057021,SAVE_M1,0x05f421,0xffffff)
        write_a1(SAVE_A1)
        pack(lambda _k:emit(0x545900))  # MOVE A1,X:(R1)+
        emit(0x44f400,1,0,0x446100)    # MOVE X0,X:(R1), the ready flag
        read_a1(SAVE_A1)
        emit(0x05f021,SAVE_M1,0x05f039,SAVE_SR,0,0,0xaf080,'exit')
    mark('busy');setx(OVERRUN,1)
    mark('exit');emit(0x44f000,SAVE);mark('resume');emit(0x61f400,MIX,12)
    for pos,label in refs:code[pos]=labels[label]
    assert BASE+len(code)<=0x4000
    return code
