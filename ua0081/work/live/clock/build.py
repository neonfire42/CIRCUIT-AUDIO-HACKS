import struct,hashlib,pathlib,sys
P=pathlib.Path
def sha(b):return hashlib.sha256(b).hexdigest()
def check(b):
 if not b:raise ValueError("verification failed")
def nib(v,n):return bytes.fromhex(' '.join('0'+x for x in f'{v:0{n}x}'))
def crc(b):
 c=0xffffffff
 for v in b:
  c^=v<<24
  for _ in range(8):c=((c<<1)^(0x04c11db7 if c>>31 else 0))&0xffffffff
 return c
def syx(b):
 h=bytes.fromhex('f000202900')
 c=crc(b)
 r=bytearray(h+bytes.fromhex('710164000000050702f7')+h+b'\x7c\0'+nib(0x572,6)+nib(len(b),8)+nib(c,8)+b'\xf7')
 for i in [*range(32,len(b),32),0]:
  bits=int.from_bytes(b[i:i+32].ljust(32,b'\xff'),'big')<<3
  r+=h+bytes([114 if i else 115])+bytes((bits>>j)&127 for j in range(252,-1,-7))+b'\xf7'
 return r
def unpack(s):
 parts=s.split(b'\xf7')
 check(parts[-1]==b'' and parts[-2][5]==115)
 size=int(''.join('%x'%v for v in parts[1][13:21]),16)
 raw=bytearray()
 for p in [parts[-2]]+parts[2:-2]:
  check(len(p)==43 and max(p[6:])<128)
  v=0
  for x in p[6:]:v=v*128+x
  check(v%8==0)
  raw+=(v>>3).to_bytes(32,'big')
 check(crc(raw[:size])==int(''.join('%x'%v for v in parts[1][21:]),16))
 return raw[:size]
def dsp():
 a=[];refs=[];labels={}
 def put(*xs):
  for x in xs:
   if isinstance(x,str):refs.append((len(a),x));x=0
   a.append(x)
 def label(k):labels[k]=0x2a5e+len(a)
 def node(n,b):
  if b>=0:
   key=f'{n},{b}'
   put(0xac420+b,key)
   node(n,b-1);label(key);node(n+(1<<b),b-1)
  else:
   for j in range(64):put(0x44f000,0x2e10+j,0x447000,0x3400+64*n+j)
   put(0x44f400,16 if n==15 else 0x800000+n+1,0x447000,0x33f0,0xaf080,'end')
 put(0x447000,0x33f1,0x44f000,0x33f0,0,0xac437,'guard',0xaf080,'end')
 label('guard')
 for bit in range(4,23):put(0xac420+bit,'end')
 label('active');node(0,3)
 label('end');put(0x44f000,0x33f1,0x61f400,0x2e10,12)
 for i,k in refs:a[i]=labels[k]
 check(0x2a5e+len(a)<=0x4000)
 return a
def arm():
 b=P('handler.o').read_bytes()
 t=struct.unpack_from('<I',b,32)[0]
 sections=[struct.unpack_from('<10I',b,t+40*i) for i in range(struct.unpack_from('<H',b,48)[0])]
 check(not any(s[1] in (4,9) and s[5] for s in sections))
 [s]=[s for s in sections if s[2]&4]
 return b[s[4]:s[4]+s[5]]
def build(stock):
 check(sha(stock)=='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da')
 original=syx(stock)
 check(sha(original)=='bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd')
 print('Official SysEx hash matched')
 im=bytearray(stock);base=0x8010000
 check(im[0xeb30:0xeb34]==bytes.fromhex('2de9f041'))
 check(struct.unpack_from('<I',im,0x19700)[0]==0x80101f0)
 check(im[0x1f0:0x1f6]==bytes.fromhex('002a5e000000'))
 off=0x1f6+3*0x274
 check(im[off:off+6]==bytes.fromhex('61f400002e10'))
 im[off:off+6]=bytes.fromhex('0bf080002a5e')
 extra=dsp()
 block=(0x2a5e+len(extra)).to_bytes(3,'big')+bytes(3)+im[0x1f6:0x1f6+3*0x2a5e]+b''.join(x.to_bytes(3,'big') for x in extra)
 struct.pack_into('<I',im,0x19700,base+len(im))
 im+=block;im+=b'\xff'*(-len(im)%4)
 delta=len(im)-0xeb34
 check(0<delta<0x400000 and delta%2==0)
 struct.pack_into('<HH',im,0xeb30,0xf000|(delta>>12),0xb800|((delta>>1)&2047))
 im+=arm()
 check(len(im)<=0x70000 and im[:0x1f0]==stock[:0x1f0])
 out=syx(im);check(unpack(out)==im)
 print('image',len(im),'syx',len(out),sha(out))
 return out,original
if __name__=='__main__':
 b=P(sys.argv[1]).read_bytes()
 a,o=build(unpack(b) if b[0]==240 else b)
 P('Tracks4486-Clock.syx').write_bytes(a)
 P('Tracks4486-Stock.syx').write_bytes(o)
