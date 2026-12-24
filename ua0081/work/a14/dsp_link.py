"""Link the main DSP program in an offline ARM application layout."""
from struct import unpack_from
from decode import decode
def link_capture(image,stock,app,slot,arm,base,words):
    def check(ok):
        if not ok:raise ValueError('DSP loader or program mismatch')
    def be24(n):return n.to_bytes(3,'big')
    table=0x19700
    expected=(0x080101f0,0x08054efc,0x08018110,0x0805587c)
    check(unpack_from('<4I',image,table)==expected)
    check(image[0x19276:0x1927a]==bytes.fromhex('0ff28847'))
    check(stock[0x1928e:0x19298]==bytes.fromhex('57f826000021fff7b4ff'))
    check(image[0x19224:0x1922e]==bytes.fromhex('b61cb5b212e0e81baa28'))
    # P memory words. Keep the stock program in its original location intact.
    old=expected[0]-app
    new=slot-app
    count=base+len(words)
    size=3*(count+2)
    check(0x2a5e<=base<count<=0x4000 and len(stock)<=new and slot+size<=arm)
    check(image[new:new+6]==be24(count)+be24(0))
    check(image[new+6:new+6+3*0x2a5e]==stock[old+6:old+6+3*0x2a5e])
    entry=new+6+3*base
    check(image[entry:new+size]==b''.join(map(be24,words)))
    check(base in decode(words,base))
    # Replace the two-word R1 load with long JSR. The callee replays it.
    tap=new+6+3*0x274
    check(image[tap:tap+6]==bytes.fromhex('61f400002e10'))
    check(words[-3:]==[0x61f400,0x2e10,12])
    image[tap:tap+6]=be24(0x0bf080)+be24(base)
    check(unpack_from('<4I',image,table)==expected)
    check(image[old:old+3*(2+0x2a5e)]==stock[old:old+3*(2+0x2a5e)])
    # Stock transfer loop reads a 16-bit count and includes two header words.
    n=int.from_bytes(image[new+1:new+3],'big')+2
    chunks=[3*min(170,n-i) for i in range(0,n,170)]
    check(sum(chunks)==size and new+sum(chunks)==entry+3*len(words))
    return dict(program=hex(slot),words=count,transfer_bytes=size,
                transfers=len(chunks),last_bytes=chunks[-1],tap=hex(0x274),
                entry=hex(base),resume=hex(0x276),hardware_verified=False)
