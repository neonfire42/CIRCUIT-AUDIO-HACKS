"""Read-only post-heap placement screening. Never grants write permission."""
from startup import unpack
from pathlib import Path
import hashlib,json,struct,sys
def check(ok):
    if not ok:raise ValueError("unexpected startup layout or overlap")
def word(b,i):return struct.unpack_from('<I',b,i)[0]
def refs(buf,a,b):
    return [hex(i) for i in range(len(buf)-3) if a<=word(buf,i)<b]
def plan(b,size,snapshot=None):
    check(hashlib.sha256(b).hexdigest()=='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da')
    data=unpack(b)
    base=0x20000000
    length,dest,terminator=struct.unpack_from('<III',b,0x4b7b8)
    start,limit,cursor=struct.unpack_from('<III',data,0x2b40)
    top=word(b,0)
    ceiling=word(b,0xd70c)
    check(base+len(data)<=dest and not terminator and dest+length<=start==cursor<limit<ceiling<top)
    check(isinstance(size,int) and size>0)
    lo=0x2004f600
    hi=lo+size+8  # two guard words
    check(limit+4096<lo<hi<=ceiling)
    sources={'application':b,'startup_data':data}
    if snapshot is not None:
        check(len(snapshot) in (top-base,top-base-1))
        s,l,c=struct.unpack_from('<III',snapshot,0x2b40)
        check(s==start and l==limit and s<=c<=l)
        sources['snapshot']=snapshot
    return dict(heap_start=hex(start),heap_limit=hex(limit),candidate=hex(lo),
        end_exclusive=hex(hi),state_bytes=size,region_bytes=hi-lo,
        app_msp_top=hex(lo),stack_capacity_above_heap=lo-limit,
        report_boundary=hex(ceiling),distance_to_report_boundary=ceiling-hi,
        initial_msp=hex(top),literal_hits={k:refs(v,lo,hi) for k,v in sources.items()},
        reservation_verified=False)
if __name__=='__main__':
    result=plan(Path(sys.argv[1]).read_bytes(),json.loads(Path('layout.json').read_text())['state_bytes'],
                Path(sys.argv[2]).read_bytes() if len(sys.argv)>2 else None)
    print(json.dumps(result,indent=2))
