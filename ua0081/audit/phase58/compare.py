import sys,re,gzip,base64,hashlib,struct,difflib
from pathlib import Path
root=Path(sys.argv[1]);sys.path.insert(0,str(root/'work/a17'))
from ch_tools import ct_fw
stock=(root/'work/probe/Tracks4486-Stock.syx').read_bytes(); assert hashlib.sha256(stock).hexdigest()=='bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd'
html=Path(sys.argv[2]).read_text();p=bytearray(gzip.decompress(base64.b64decode(re.search(r"atob\('([^']+)'\)",html)[1])))
for i in range(len(stock)-44):p[i]^=stock[i]
for i in range(1,45):p[-i]^=stock[-i]
assert hashlib.sha256(p).hexdigest()==re.search(r"approvedDigest\s*=\s*['\"]([a-f0-9]{64})",html)[1]
a=ct_fw.decode(bytes(p))['image'];b=Path(sys.argv[3]).read_bytes();s=ct_fw.decode(stock)['image'];slot=(len(s)+15)&~15;arm=(slot+6+14720*3+15)&~15
print('image lengths',len(a),len(b),'delta',len(b)-len(a));print('markers',a[0x1e8:0x1ee],b[0x1e8:0x1ee]);print('DSP identical',a[slot:arm]==b[slot:arm]);print('ARM offset',hex(arm));print('reference hash',hashlib.sha256(a).hexdigest());print('candidate hash',hashlib.sha256(b).hexdigest())
# Compare aligned halfwords, ignoring no differences; matching runs are evidence only, not function boundaries.
x=list(struct.unpack('<%dH'%((len(a)-arm)//2),a[arm:len(a)-(len(a)-arm)%2]));y=list(struct.unpack('<%dH'%((len(b)-arm)//2),b[arm:len(b)-(len(b)-arm)%2]));m=difflib.SequenceMatcher(None,x,y,autojunk=True); blocks=m.get_matching_blocks();print('matching halfwords',sum(z.size for z in blocks),'of',len(x));print('largest matching runs (reference offset, candidate offset, bytes)');
for z in sorted(blocks,key=lambda z:z.size,reverse=True)[:15]:print(hex(arm+2*z.a),hex(arm+2*z.b),2*z.size)

print("identity bytes",hex(a[0xee2f]),hex(b[0xee2f]))
for tag,i,j,k,l in m.get_opcodes():
 if tag!="equal" and max(j-i,l-k)>=8: print(tag,hex(arm+2*i),hex(arm+2*j),hex(arm+2*k),hex(arm+2*l))
