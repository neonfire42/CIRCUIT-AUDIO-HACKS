"""Read-only 4486 heap audit. A size fit never authorizes a RAM reservation."""
from pathlib import Path
import struct,sys,json,hashlib
BASE=0x20000000
def audit(start,limit,cursor,size):
    if not BASE<=start<=cursor<=limit<=BASE+0x50000 or (start|cursor|limit)&3 or not 0<size<=0x50000:
        raise ValueError("invalid heap metadata or request")
    needed=(size+3)&~3
    return dict(available=limit-cursor,requested=needed,shortfall=max(0,needed-(limit-cursor)),reservation_verified=False)
def main():
    b=Path(sys.argv[1]).read_bytes()
    if hashlib.sha256(b).hexdigest()!='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da':
        raise ValueError("wrong application")
    if b[0xd7d8:0xd800]!=bytes.fromhex('084a0146536811f0030f184602d089088900091dc91813688b4201d201be03e051607047442b0020'):
        raise ValueError("allocator changed")
    fields=(0x20006a58,0x20044e58,0x20044d68)
    source="public reference"
    if len(sys.argv)==3:
        fields=struct.unpack_from('<III',Path(sys.argv[2]).read_bytes(),0x2b40)
        source="supplied snapshot"
    size=json.loads(Path(__file__).with_name('layout.json').read_text())['state_bytes']
    print(source,audit(*fields,size))
    if audit(*fields,size)['shortfall']:return 2
    return 0
if __name__=='__main__':sys.exit(main())
