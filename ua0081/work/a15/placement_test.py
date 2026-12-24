from placement import *
b=Path(sys.argv[1]).read_bytes()
p=plan(b,1800)
check(p['candidate']=='0x2004f600' and p['end_exclusive']=='0x2004fd10')
check(p['stack_capacity_above_heap']==0xa7a8 and p['region_bytes']==1808)
check(not p['reservation_verified'])
check(refs(b'x'+struct.pack('<III',10,15,16),10,16)==['0x1','0x5'])
for img,n,dump in [(b,0,None),(b,2041,None),(b,1800,b''),(b,1800,bytes(327680)),(b[:-1],1800,None)]:
    try:plan(img,n,dump)
    except ValueError:continue
    raise AssertionError('invalid input accepted')
print('Placement boundaries, unaligned literals and invalid inputs passed')
