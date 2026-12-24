from pathlib import Path
import sys, hashlib, runpy
root=Path(__file__).resolve().parent
stock=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(stock).hexdigest()=="bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd"
raw=runpy.run_path(str(root/'work/probe/build.py'))['unpack'](stock)
(root/'work/probe/Tracks4486-Stock.syx').write_bytes(stock)
(root/'work/probe/base.bin').write_bytes(raw)
preview=bytearray(raw[0x1f6:0x1f6+3*0x2a5e])
for addr,target in [(0x44,0x34d7),(0x10f,0x38e5),(0x23c,0x0),(0x274,0x0)]:
 if target: preview[3*addr:3*addr+6]=bytes.fromhex('0bf080')+target.to_bytes(3,'big')
# Exact hook targets recovered from the saved preview.
preview[1716:1722]=bytes.fromhex("0bf080003200")
preview[1884:1890]=bytes.fromhex("0bf080002a60")
preview.extend((root/'audit/phase30/extension.u24be').read_bytes())
assert hashlib.sha256(preview).hexdigest()=="1fd31ddd3407580a2e7409290febbd490e00eb2bb7ad0c167ae749e300a12206"
(root/'audit/phase30/UNSAFE-startup-preview.u24be').write_bytes(preview)
print('Stock and DSP preview verified')
