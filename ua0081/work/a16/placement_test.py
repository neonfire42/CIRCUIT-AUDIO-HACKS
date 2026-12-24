from placement import *
b=Path(sys.argv[1]).read_bytes()
p=plan(b,1856)
check(p['candidate']=='0x2004f600' and p['end_exclusive']=='0x2004fd48')
check(p['stack_capacity_above_heap']==0xa7a8 and p['region_bytes']==1864)
check(not p['reservation_verified'])
check(refs(b'x'+struct.pack('<III',10,15,16),10,16)==['0x1','0x5'])
for img,n,dump in [(b,0,None),(b,2041,None),(b,1856,b''),(b,1856,bytes(327680)),(b[:-1],1856,None)]:
    try:plan(img,n,dump)
    except ValueError:continue
    raise AssertionError('invalid input accepted')
print('Placement boundaries, unaligned literals and invalid inputs passed')
