"""Offline verification only. Supply public flash dump and RAM snapshot."""
import hashlib,sys,struct,tempfile,subprocess,pathlib
P=pathlib.Path
flash,ram=[P(p).read_bytes() for p in sys.argv[1:]]
app=flash[65536:65536+314844]
if hashlib.sha256(app).hexdigest()!='b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da':
    sys.exit('Unexpected application version')
def word(b,i): return struct.unpack_from('<I',b,i)[0]
addr=word(flash,0x3bae4)
for offset in (12,4,0):
    if not 0x20000000<=addr<0x20050000: sys.exit('Unexpected pointer')
    addr=word(ram,addr-0x20000000+offset)
if addr!=0x20003414 or word(ram,0x3414)!=0x40003800: sys.exit('Unexpected SPI state')
div=2<<((word(ram,0x3414+28)>>3)&7)
print('SPI2 divider',div,'estimated MHz at 30 MHz APB1:',30/div)
with tempfile.TemporaryDirectory() as tmp:
    root=P(tmp)
    (root/'fixture.inc').write_text(','.join(map(str,flash[0x59a90:0x59a90+94])))
    for n in (2,8):
        subprocess.run(['clang','-O2','-DCHECK','-DREAL_CONFIG',f'-DCAP={n}','-I',tmp,str(P(__file__).with_name('tracks_usb.c')),'-o',str(root/'check')],check=True)
        subprocess.run([str(root/'check')],check=True)
