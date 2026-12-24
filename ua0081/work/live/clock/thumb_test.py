"""Small Thumb subset runner for the packaged handler. Stock calls are stubs."""
from build import P,unpack,struct
image=unpack(P('Tracks4486-Clock.syx').read_bytes())
a,b=struct.unpack_from('<HH',image,0xeb30)
assert a&0xfc00==0xf000 and b&0xf800==0xb800
entry=0xeb34+((a&1023)<<12)+((b&2047)<<1)
code=image[entry:]
mask=0xffffffff
def run(k,port=0,state=16,counter=1,step=1800,mutate=None,size=96,dsp=None):
 buf=bytearray([240,125,67,65,k]+[0]*90+[247])
 if mutate is not None:buf[mutate]^=1
 r=[port,0x1000,17,13,44,55,66,77,88,99,100,101,102,0x9000,0xc001,0]
 init=r.copy();m={0x40003800:0x347,0x40023808:0x1400,0x1000:0x2000,0x1004:size,0x2000030c:0x3000,0x200069f4:0x4000,0xe0001000:counter,0xe0001004:0xfffff100}
 locked=False;sent=None;reads=0;pc=0;cmp=None
 def push(regs):
  for i in reversed(regs):r[13]-=4;m[r[13]]=r[i]
 def pop(regs):
  for i in regs:r[i]=m[r[13]];r[13]+=4
 def half(p):return struct.unpack_from('<H',code,p)[0]
 for _ in range(4000):
  op=half(pc);pc+=2
  t=op&7;n=(op>>3)&7;u=(op>>8)&7;imm=op&255
  if op==0xb5f7:push([0,1,2,4,5,6,7,14])
  elif op in (0xe8bd,0xe92d):
   bits=half(pc);pc+=2
   (pop if op==0xe8bd else push)([j for j in range(16) if bits>>j&1])
  elif op==0xbdf7:
   pop([0,1,2,4,5,6,7,15])
   assert r[15]==init[14] and r[4:14]==init[4:14] and not locked and sent
   return sent,reads
  elif op==0x4718:
   assert r[3]==0x801eb35 and r[:3]==init[:3] and r[13]==init[13]-24 and not locked
   return None,0
  elif op==0x4798:
   assert r[13]%8==0
   f=r[3];result=0
   if f==0x8021065:assert r[0]==0x300c and not locked;locked=True
   elif f==0x8029029:assert locked and m[r[0]]==0x300c;locked=False
   elif f==0x80292f9:assert locked and r[:3]==[0,0x80000000,0x33f0]
   elif f==0x8029345:
    assert locked and r[0]==0
    addr=r[1];reads+=1
    assert addr==0x33f0 or 0x3400<=addr<0x3800
    result=dsp[addr]<<8 if dsp is not None else state<<8 if addr==0x33f0 else (((addr-0x3400)*317)&65535)<<16
    m[0xe0001004]=(m[0xe0001004]+step)&mask
   elif f==0x8020c91:
    assert not locked and r[:2]==[0x4000,1] and m[r[2]]==0x2000
    sent=bytes(buf[:m[r[2]+4]])
   else:raise ValueError(hex(f))
   r[:4]=[result,0xdead,0xbeef,0xffff]
  elif op>>11==9:r[u]=struct.unpack_from('<I',code,((pc+2)&~3)+4*imm)[0]
  elif op>>11==13:r[t]=m[r[n]+4*((op>>6)&31)]
  elif op>>11==15:r[t]=buf[r[n]-0x2000+((op>>6)&31)]
  elif op>>11==14:buf[r[n]-0x2000+((op>>6)&31)]=r[t]&255
  elif op>>9==0x2a:buf[r[n]-0x2000+r[(op>>6)&7]]=r[t]&255
  elif op>>11==18:m[r[13]+imm*4]=r[u]
  elif op>>11==19:r[u]=m[r[13]+imm*4]
  elif op>>11==21:r[u]=r[13]+imm*4
  elif op>>8==0xb0:r[13]+=(-1 if imm&128 else 1)*(imm&127)*4
  elif op>>11==4:r[u]=imm
  elif op>>11==5:cmp=r[u]-imm
  elif op>>11 in (6,7):
   r[u]=(r[u]+(imm if op>>11==6 else -imm))&mask;cmp=r[u]
  elif op>>12==13:
   if {0:cmp==0,1:cmp!=0,3:cmp<0,9:cmp<=0}[(op>>8)&15]:pc+=2+2*(imm if imm<128 else imm-256)
  elif op>>11==28:pc+=2+2*(op&2047)
  elif op>>8==0x46:r[t]=r[(op>>3)&15]
  elif op==0x40b1:r[1]=r[1]<<r[6]&mask
  elif op==0x1a40:r[0]=(r[0]-r[1])&mask;cmp=r[0]
  elif op>>11==0:r[t]=r[n]<<((op>>6)&31)&mask
  elif op>>11==1:r[t]=r[n]>>((op>>6)&31)
  else:
   w=half(pc);pc+=2
   if op==0xf894:r[w>>12]=buf[r[4]-0x2000+(w&4095)]
   elif op==0xf243:r[(w>>8)&15]=0x3000+((w>>12)<<8)+(w&255)
   elif (op,w)==(0xf04f,0x4100):r[1]=0x80000000
   elif (op,w)==(0xf505,0x5550):r[5]+=0x3400
   elif (op,w)==(0xf011,0x0f01):cmp=r[1]&1
   elif (op,w)==(0xf000,0x017f):r[1]=r[0]&127
   else:raise ValueError(hex(op),hex(w))
 raise ValueError('instruction limit')
if __name__=='__main__':
 assert run(64)[0]==bytes([240,125,67,66,64,0,247])
 for k in range(64):
  p,c=run(k);assert c==17 and p[:6]==bytes([240,125,67,66,k,0]) and p[-1]==247
  for j in range(16):
   z=p[6+3*j:9+3*j];assert sum(x<<(7*i) for i,x in enumerate(z))==((16*k+j)*317)&65535
  assert run(k,state=0)[0][5]==1
 for k,v in [(66,0x347),(67,0x1400)]:
  p,c=run(k);assert c==0 and sum(x<<(7*i) for i,x in enumerate(p[6:-1]))==v
 for k in range(68,128):assert run(k)[0] is None
 for pos in (0,1,2,3,95):assert run(64,mutate=pos)[0] is None
 for port in (1,2):assert run(64,port=port)[0] is None
 for size in (0,1,95,97,1024):assert run(64,size=size)[0] is None
 for step in (1,1800,85000):
  p,c=run(65,step=step);assert c==44 and sum(x<<(7*i) for i,x in enumerate(p[6:-1]))==step*44
 assert run(65,counter=0)[0][5]==run(65,step=0)[0][5]==1
 print('Handler model passed: 64 pages, busy, passthrough, timing and wraparound')
