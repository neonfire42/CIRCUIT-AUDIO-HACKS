"""Offline layout check only. Output contains no stock bytes or install hooks."""
import struct as st,subprocess,sys,hashlib,tempfile,json
from pathlib import Path
from packed import generate,BASE
def require(v):
 if not v:raise ValueError('invalid layout, relocation or source')
def align(x,a=4):return (x+a-1)//a*a
def word(b,i):return st.unpack_from('<I',b,i)[0]
def link(obj,base):
 require(obj[:6]==b'\x7fELF\x01\x01' and st.unpack_from('<H',obj,18)[0]==40)
 h=word(obj,32);count,stridx=st.unpack_from('<HH',obj,48)
 sections=[st.unpack_from('<10I',obj,h+i*40) for i in range(count)]
 def raw(i):
  s=sections[i];return obj[s[4]:s[4]+s[5]]
 def name(i,j):return raw(i)[j:].split(b'\0')[0].decode()
 names=[name(stridx,s[0]) for s in sections]
 offsets={};data=bytearray()
 for i,s in enumerate(sections):
  if not s[2]&2 or not s[5] or names[i]=='.ARM.exidx':continue
  require(names[i] in ('.text','.rodata') and s[1]==1)
  data+=bytes(align(base+len(data),s[8])-base-len(data))
  offsets[i]=len(data);data+=raw(i)
 sym=names.index('.symtab');symbols=[];export={}
 for n,v,size,info,_,sec in st.iter_unpack('<IIIBBH',raw(sym)):
  target=base+offsets[sec]+v if sec in offsets else None
  symbols.append(target)
  if info>>4==1 and target is not None:export[name(sections[sym][6],n)]=target
 reloc=0
 for i,s in enumerate(sections):
  if s[1] not in (4,9) or s[7] not in offsets:continue
  require(s[1]==9 and s[6]==sym)
  for off,r in st.iter_unpack('<II',raw(i)):
   target=symbols[r>>8];kind=r&255;p=offsets[s[7]]+off
   require(target is not None and 0<=p<=len(data)-4)
   if kind==2:
    val=target+word(data,p);require(base<=val<base+len(data))
    st.pack_into('<I',data,p,val)
   else:
    require(kind in (10,30) and target&1)
    a,b=st.unpack_from('<HH',data,p)
    require(a==0xf7ff and b==(0xfffe if kind==10 else 0xbffe))
    delta=(target&~1)-(base+p+4)
    require(-0x400000<=delta<0x400000 and not delta%2)
    a=0xf000|((delta>>12)&0x7ff);b=(0xf800 if kind==10 else 0xb800)|((delta>>1)&2047)
    st.pack_into('<HH',data,p,a,b)
    signed=((a&1023)<<12)|((b&2047)<<1)
    if a&1024:signed-=1<<22
    require(base+p+4+signed==target-1)
   reloc+=1
 require('service' in export and 'candidate_descriptor' in export)
 return data,export,reloc
stock=Path(sys.argv[1]).read_bytes()
require(hashlib.sha256(stock).hexdigest()=='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da')
require(word(stock,0x12910)==0x805a4bc and word(stock,0x4a4bc+40)==0x80228f9)
app=0x8010000;slot=align(app+len(stock),16)
dsp=generate()
require(BASE+len(dsp)<=0x4000)
require(stock[0x1f0:0x1f6]==bytes.fromhex('002a5e000000'))
arm=align(slot+6+3*(BASE+len(dsp)),16)
with tempfile.TemporaryDirectory() as t:
 obj=Path(t)/'runtime.o'
 subprocess.run(['clang','-target','arm-none-eabi','-mcpu=cortex-m7','-mthumb','-ffreestanding','-Oz','-DTARGET_4486',f'-DCAPTURE_SLOT={slot}u','-c','runtime.c','-o',obj],check=True)
 code,symbols,n=link(obj.read_bytes(),arm)
require(symbols['full_speed_get']&1)
require(symbols['state_binding']%4==0 and word(code,symbols['state_binding']-arm)==0)
end=arm+len(code)
require(end<=0x8080000)
ram=word(code,symbols['state_bytes']-arm)
result=dict(arm_bytes=len(code),arm_base=hex(arm),relocations=n,dsp_extra_words=len(dsp),dsp_end_exclusive=hex(BASE+len(dsp)),state_bytes=ram,remaining_flash=0x8080000-end,arm_sha256=hashlib.sha256(code).hexdigest(),symbols={k:hex(v) for k,v in symbols.items()})
print({k:v for k,v in result.items() if k!='symbols'})
Path('layout.json').write_text(json.dumps(result,indent=2))
# Build an inert, in-memory layout only. Nothing redirects the stock loader.
# Confirm the displaced R1 setup is replayed before returning.
tap=0x1f6+3*0x274
require(stock[tap:tap+6]==bytes.fromhex('61f400002e10'))
require(dsp[-3:]==[0x61f400,0x2e10,12])
combined=bytearray(stock)
combined+=bytes([255])*(slot-app-len(combined))
combined+=(BASE+len(dsp)).to_bytes(3,'big')+bytes(3)
combined+=stock[0x1f6:0x1f6+3*0x2a5e]
combined+=bytes((BASE-0x2a5e)*3)
combined+=b''.join(w.to_bytes(3,'big') for w in dsp)
require(app+len(combined)<=arm)
combined+=bytes([255])*(arm-app-len(combined))+code
require(app+len(combined)==end and combined[:len(stock)]==stock)
require(combined[arm-app:]==code)
print('Stock unchanged, DSP and ARM offline layout verified')
