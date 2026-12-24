from build import *
im=unpack(P('Tracks4486-Clock.syx').read_bytes())
a,b=struct.unpack_from('<HH',im,0xeb30)
entry=0xeb34+((a&1023)<<12)+((b&2047)<<1)
assert im[entry:]==arm()
blk=struct.unpack_from('<I',im,0x19700)[0]-0x8010000
assert blk==314844
code=dsp()
assert im[blk+6+3*0x2a5e:][:len(code)*3]==b''.join(v.to_bytes(3,'big') for v in code)
m={0x33f0:0x800000}
for tick in range(19):
 m.update({0x2e10+j:((tick*64+j)*317&65535)<<8 for j in range(64)})
 x=123;pc=0
 for _ in range(220):
  op=code[pc];pc+=1
  if op==12:break
  if not op:continue
  v=code[pc];pc+=1
  if op==0x447000:m[v]=x
  elif op==0x44f000:x=m[v]
  elif op==0x44f400:x=v
  elif op==0xaf080 or (op&~31==0xac420 and x&(1<<(op&31))):pc=v-0x2a5e
  elif op==0x61f400:r1=v
  else:assert op&~31==0xac420
 else:raise ValueError()
 assert x==123 and r1==0x2e10
assert m[0x33f0]==16 and [m[0x3400+i] for i in range(1024)]==[((i*317)&65535)<<8 for i in range(1024)]
print('Image entry, DSP placement, capture, stop and register model passed')
