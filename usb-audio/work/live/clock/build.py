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
