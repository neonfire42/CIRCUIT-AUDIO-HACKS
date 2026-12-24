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
struct.pack_into('<I',candidate,binding,0x20044e60)
require(word(candidate,binding)==0x20044e60)
require(bytes.fromhex('0b2402010202100180bb0009058205c400010000') in candidate[len(stock):])
# The stock identity handler loads its 17-byte response from flash with ADR.
# Keep its request, manufacturer, family and model unchanged.
identity_request = bytes.fromhex('f0 7e 7f 06 01 f7')
stock_identity = bytes.fromhex('f0 7e 00 06 02 00 20 29 01 64 00 00 01 01 23 06 f7')
a6_identity = stock_identity[:-2] + bytes.fromhex('46 f7')
identity_offset = 0xee20
adr_offset = 0xec64
adr = struct.unpack_from('<H', stock, adr_offset)[0]
require(adr & 0xff00 == 0xa100)
require(((adr_offset + 4) & ~3) + (adr & 255) * 4 == identity_offset)
require(candidate[0xee18:0xee1e]==identity_request)
require(candidate[identity_offset:identity_offset+17]==stock_identity)
candidate[identity_offset:identity_offset+17]=a6_identity
require(len(changes)==16)
packet=diag['syx'](candidate)
require(diag['unpack'](packet)==candidate)
report=dict(application_bytes=len(candidate),sha256=hashlib.sha256(candidate).hexdigest(),
 usb_capture='stereo PCM16 48000 Hz IN 0x82',midi_diagnostic=hex(entry),tone_query='F0 7D 43 41 54 F7',status_query='F0 7D 43 41 53 F7',
 identity_request=identity_request.hex(" ").upper(),
 identity_reply=a6_identity.hex(" ").upper(),
 sysex_messages=packet.count(247),ram_reservation='simulated',hardware_verified=False,
 installable=False)
Path('audio_candidate.json').write_text(json.dumps(report,indent=2)+'\n')
print(report)
