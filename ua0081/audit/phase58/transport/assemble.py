from pathlib import Path
import re, hashlib
root=Path(__file__).parent
src=(root/'duplex_gate.asm').read_text()
# Avoid signed conditional encoding inferred from short form: use stock-proven JGT with reversed test via zero equality and sign bit of A1? retain JLT explicitly inferred.
base=0x34d7
stock={}
for line in (root.parent.parent/'stock-full.asm').read_text().splitlines():
 m=re.match(r'P:\$[0-9A-F]+\s+([0-9A-F]{6})(?: ([0-9A-F]{6}))?\s+(.*)',line)
 if m:stock[m[3].strip()]=[int(x,16) for x in m.groups()[:2] if x]
labels={}
def enc(s,resolve):
 def target(t):return int(t[1:],16) if t.startswith('$') else labels[t] if resolve else 0
 m=re.fullmatch(r'(jset|jclr) #(\d+),x0,>(\w+)',s)
 if m:return [0x0ac400+(0x20 if m[1]=='jset' else 0)+int(m[2]),target(m[3])]
 m=re.fullmatch(r'(jmp|jlt|jgt|jeq) >(\$?\w+)',s)
 if m:return [dict(jmp=0x0af080,jlt=0x0af0a9,jgt=0x0af0a7,jeq=0x0af0aa)[m[1]],target(m[2])]
 m=re.fullmatch(r'move #>\$([0-9a-f]+),x0',s)
 if m:return [0x44f400,int(m[1],16)]
 m=re.fullmatch(r'move x:\$([0-9a-f]+),(x0|r0|a)',s)
 if m:return [dict(x0=0x44f000,r0=0x60f000,a=0x56f000)[m[2]],int(m[1],16)]
 m=re.fullmatch(r'move (x0|r0|a1),x:\$([0-9a-f]+)',s)
 if m:return [dict(x0=0x447000,r0=0x607000,a1=0x547000)[m[1]],int(m[2],16)]
 m=re.fullmatch(r'(cmp|sub) #\$([0-9a-f]+),a',s)
 if m:return [0x0140c5 if m[1]=='cmp' else 0x0140c4,int(m[2],16)]
 m=re.fullmatch(r"move #\$([0-9a-f]{2}),x0",s)
 if m:return [0x240000+(int(m[1],16)<<8)]
 if s in stock:return stock[s]
 if s=='nop':return [0]
 if s=='rti':return [4]
 raise ValueError(s)
lines=[s for l in src.splitlines() if (s:=l.split(';')[0].strip())]
pc=base
for s in lines:
 if s.endswith(':'):labels[s[:-1]]=pc
 else:pc+=len(enc(s,False))
words=[];listing=[]
for s in lines:
 if s.endswith(':'):continue
 w=enc(s,True);listing.append(f'{base+len(words):04x}  '+ ' '.join(f'{v:06x}' for v in w)+'  '+s);words+=w
assert base+len(words)<=0x4000
blob=b''.join(w.to_bytes(3,'big') for w in words)
(root/'candidate.u24be').write_bytes(blob);(root/'listing.txt').write_text('\n'.join(listing)+'\n');(root/'duplex_gate.asm').write_text(src)
print(f'{len(words)} words, P:{base:04x}..{base+len(words)-1:04x}; {0x4000-base-len(words)} words remain; SHA256 {hashlib.sha256(blob).hexdigest()}')
print('Candidate encoding only; JLT long inferred from stock short condition; external disassembly required. No vector patched.')
