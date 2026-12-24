"""Offline DSP56300 playback emitter. Never link with the 28-slot recording build.
Requires initialized control words, a fenced single producer, and a completed
input block at the mixer entry. No SPI or device writes in this module."""
BASE=0x3200
HOOK=0x23c
CURSOR=0xffd
# Last two 44-word recording slots are reserved for this prototype.
PCM=0x3d90+3*44
MODE,READY,SAVE_X,SAVE_M,SAVE_A,SAVE_SR,TMP=range(PCM+43,PCM+50)
ENABLE=0x506c79
DISPLACED=(0x6df000,CURSOR)
def emit():
    code=[];labels={};refs=[]
    def put(*words):
        for w in words:
            if isinstance(w,str):refs.append((len(code),w));w=0
            code.append(w)
    def mark(label):labels[label]=BASE+len(code)
    def require(reg,value,bits,label):
        for bit in bits:
            put((0xac000 if value&(1<<bit) else 0xac020)+(reg<<8)+bit,label)
    # R5 is dead at this site. Reload it just as stock does before returning.
    put(0x65f000,MODE,0,0)
    require(21,ENABLE,range(24),'bypass')
    put(0x447000,SAVE_X)
    put(*DISPLACED,0,0)
    require(21,0x1000,[0,*range(10,24)],'exit')
    put(0x057025,SAVE_M,0x05f425,1023,0x44f000,READY,0,0)
    require(4,1,range(24),'mute')
    # Preserve SR and A1. Logical shifts use the same 24-bit mode
    # required by the recording packer. A0 and A2 are never used.
    put(0x057039,SAVE_SR,0x547000,SAVE_A)
    def load(addr):put(0x54f000,addr)
    def left(n):put(0xc1e80+2*n)
    def right(n):put(0xc1ec0+2*n)
    def output():put(0x5c5d00)
    for i in range(0,42,2):
        load(PCM+i);right(8);left(8);output()
        load(PCM+i);left(16);put(0x547000,TMP)
        load(PCM+i+1);right(16);left(8)
        put(0x44f000,TMP,0,0x200042);output()
        load(PCM+i+1);left(8);output()
    load(PCM+42);right(8);left(8);output()
    load(SAVE_A);put(0x05f039,SAVE_SR,0,0)
    # Acknowledge only after the final sample. A producer may publish
    # while the mute branch runs, so that branch must never clear READY.
    put(0x44f400,0,0,0x447000,READY,0xaf080,'restore')
    mark('mute')
    put(0x44f400,0,0)
    put(*([0x4c5d00]*64))
    mark('restore')
    put(0x05f025,SAVE_M,0,0)
    mark('exit')
    put(0x44f000,SAVE_X)
    mark('bypass')
    put(*DISPLACED,0,0,12)
    for i,label in refs:code[i]=labels[label]
    assert BASE+len(code)<0x4000 and PCM+68<=0x3e90
    return code
