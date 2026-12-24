"""Offline layout check only. Output contains no stock bytes or install hooks."""
import struct as st,subprocess,sys,hashlib,tempfile,json
from pathlib import Path
from packed import generate,BASE
from arm_layout import align, link, require, word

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
