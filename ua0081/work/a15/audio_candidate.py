"""Link capture and MIDI diagnostics together for offline analysis only."""
from integrate import image,stock,app,symbols,branch,changes,require,word,Path,hashlib,json,struct
import os,runpy
root=Path.cwd()
try:
 os.chdir('../observe')
 status=symbols['status4486']
 require(status&1 and app<status<app+len(image))
 src=Path('observe2.s').read_text()
 require(src.count('\npass:')==1)
 src=src.replace('\npass:',f"""
 cmp r5,#83
 beq query_audio
 cmp r5,#84
 bne pass
query_audio:
 mov r1,r5
 sub sp,#80
 add r4,sp,#8
 mov r0,r4
 ldr r3,={status:#x}
 blx r3
 mov r7,r0
 b send
pass:""")
 diag=runpy.run_path('observe2.py',init_globals={'assembly':src.encode()},run_name='combined_diagnostic')
 require(struct.pack('<I',status) in diag['code'])
finally:
 os.chdir(root)
require(diag['b']==stock)
candidate=bytearray(image)
# Independent USB marker in the ROM string used by the stock product getter.
# Thumb ADR at 0x159ec (aligned PC 0x159f0) targets 0x15a54.
usb_name_offset=0x15a54
stock_usb_name=b'Circuit Tracks\0'
usb_name=b'Circuit Trk 15\0'
require(len(usb_name)==len(stock_usb_name))
require(word(stock,0x15a20)==0x20003690)
from startup import unpack as expand_startup
require(expand_startup(stock)[0x3690:0x36a2]==bytes.fromhex('12010002ef02014035123901000201020301'))
product_adr=struct.unpack_from('<H',stock,0x159ec)[0]
require(product_adr&0xff00==0xa000 and 0x159f0+4*(product_adr&255)==usb_name_offset)
require(candidate[usb_name_offset:usb_name_offset+len(stock_usb_name)]==stock_usb_name)
candidate[usb_name_offset:usb_name_offset+len(usb_name)]=usb_name
# Verify the zero-fill handler, terminator and exact exclusive end.
require(0x4b7b4+struct.unpack_from('<i',stock,0x4b7b4)[0]-1==0xa7ea)
require(struct.unpack_from('<III',candidate,0x4b7b8)==(0x2d50,0x20003d04,0))
struct.pack_into('<I',candidate,0x4b7b8,0x2d54)
require(sum(struct.unpack_from('<II',candidate,0x4b7b8))==0x20006a58)
require(candidate[0x4b7bc:0x4b7d8]==stock[0x4b7bc:0x4b7d8])
candidate.extend(b'\xff'*(-len(candidate)%4))
entry=app+len(candidate)
candidate.extend(diag['code'])
off=0xeb94
require(candidate[off:off+4]==branch(off,0x801ec54,True))
require(all(abs(item['offset']-off)>=4 for item in changes))
candidate[off:off+4]=branch(off,entry,True)
require(app+len(candidate)<=0x8080000)
# Simulate a successful reservation in a private copy. No flash file is emitted.
binding=symbols['state_binding']-app
require(word(candidate,binding)==0)
struct.pack_into('<I',candidate,binding,0x2004f600)
require(word(candidate,binding)==0x2004f600)
require(bytes.fromhex('0b2402010202100180bb0009058205c400010000') in candidate[len(stock):])
# The stock identity handler loads its 17-byte response from flash with ADR.
# Keep its request, manufacturer, family and model unchanged.
identity_request = bytes.fromhex('f0 7e 7f 06 01 f7')
stock_identity = bytes.fromhex('f0 7e 00 06 02 00 20 29 01 64 00 00 01 01 23 06 f7')
a15_identity = stock_identity[:-2] + bytes.fromhex('55 f7')
identity_offset = 0xee20
adr_offset = 0xec64
adr = struct.unpack_from('<H', stock, adr_offset)[0]
require(adr & 0xff00 == 0xa100)
require(((adr_offset + 4) & ~3) + (adr & 255) * 4 == identity_offset)
require(candidate[0xee18:0xee1e]==identity_request)
require(candidate[identity_offset:identity_offset+17]==stock_identity)
candidate[identity_offset:identity_offset+17]=a15_identity
require(len(changes)==18)
packet=diag['syx'](candidate)
require(diag['unpack'](packet)==candidate)
report=dict(application_bytes=len(candidate),sha256=hashlib.sha256(candidate).hexdigest(),
 usb_capture='stereo PCM16 48000 Hz IN 0x82',midi_diagnostic=hex(entry),tone_query='F0 7D 43 41 54 F7',status_query='F0 7D 43 41 53 F7',
 usb_product_name='Circuit Trk 15',usb_device_revision='0x0215',
 dsp_payload_words=43,audio_status_version=7,
 identity_request=identity_request.hex(" ").upper(),
 identity_reply=a15_identity.hex(" ").upper(),
 sysex_messages=packet.count(247),ram_reservation='above application MSP; hardware unverified',hardware_verified=False,
 installable=False)
Path('audio_candidate.json').write_text(json.dumps(report,indent=2)+'\n')
print(report)
