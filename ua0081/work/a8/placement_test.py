from placement import *
b=Path(sys.argv[1]).read_bytes()
p=plan(b,1784)
check(p['candidate']=='0x20044e60' and p['end_exclusive']=='0x20045560')
check(not p['reservation_verified'])
check(refs(b'x'+struct.pack('<III',10,15,16),10,16)==['0x1','0x5'])
for img,n,dump in [(b,0,None),(b,65536,None),(b,1784,b''),(b,1784,bytes(327680)),(b[:-1],1784,None)]:
    try:plan(img,n,dump)
    except ValueError:continue
    raise AssertionError('invalid input accepted')
print('Placement boundaries, unaligned literals and invalid inputs passed')
