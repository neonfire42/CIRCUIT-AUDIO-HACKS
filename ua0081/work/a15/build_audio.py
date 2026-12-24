"""Produce a local engineering SysEx artifact only. No MIDI access."""
from audio_candidate import packet, candidate, report, changes, app, stock, entry, binding, Path, json, hashlib, struct, require, diag, a15_identity, identity_offset, identity_request, usb_name, usb_name_offset
from layout import slot, BASE, dsp, arm, symbols
from msp_test import verify_msp
from tempfile import TemporaryDirectory
import os
def verify(data):
    require(data==packet and diag['unpack'](data)==candidate)
    messages=data.split(b'\xf7')
    require(messages.pop()==b'' and len(messages)==report['sysex_messages'])
    require(all(m.startswith(bytes.fromhex('f000202900')) and max(m[1:])<=127 for m in messages))
    require(messages[0]==Path('../live/clock/Tracks4486-Stock.syx').read_bytes().split(b'\xf7')[0])
    require(messages[1][5:13]==bytes.fromhex('7c00000000050702'))
    pages=messages[-1:]+messages[2:-1]
    require(pages[0][5]==115 and all(m[5]==114 for m in pages[1:]))
    raw=bytearray()
    for m in pages:
        bits=''.join(format(v,'07b') for v in m[6:])
        require(len(bits)==259 and bits[-3:]=='000')
        raw.extend(int(bits[:256],2).to_bytes(32,'big'))
    require(raw[:len(candidate)]==candidate and raw[len(candidate):]==b'\xff'*(-len(candidate)%32))
    require(raw[:0x1f0]==stock[:0x1f0])
    def target(i):
        a,b=struct.unpack_from('<HH',raw,i)
        require(a&0xfc00==0xf000 and b&0xb800==0xb800)
        return app+i+4+((a&1023)<<12)+((b&2047)<<1)
    touched=set()
    for h in changes:
        i=h['offset']
        dest=int(h['target'],16)
        if 0x4a4bc<=i<0x4a4fc: require(struct.unpack_from('<I',raw,i)[0]==dest)
        else: require(target(i)==dest-1)
        touched.update(range(i,i+4))
    require(target(0xeb94)==entry)
    for i in (0xeb94,0x4b7b8):touched.update(range(i,i+4))
    require(raw[0xee18:0xee1e]==identity_request)
    require(raw[identity_offset:identity_offset+17]==a15_identity)
    touched.add(identity_offset+15)
    require(raw[usb_name_offset:usb_name_offset+len(usb_name)]==usb_name)
    touched.update(range(usb_name_offset,usb_name_offset+len(usb_name)))
    require(all(x==y or i in touched for i,(x,y) in enumerate(zip(stock,raw))))
    require(raw[binding:binding+4]==struct.pack('<I',0x2004f600))
    # Verify both compiled shims, including the literal pool. This confirms
    # the reset return address, scheduler fallback and lack of stack spills.
    reset=(symbols['reset_msp4486']&~1)-app
    scheduler=(symbols['scheduler_msp4486']&~1)-app
    reset_code=bytes.fromhex('034880f3088803488646034800470000')
    reset_code+=struct.pack('<III',0x2004f600,0x0805c011,0x0801bc79)
    scheduler_code=bytes.fromhex('0549884201d1054802e0054900220a6080f3088803480047')
    scheduler_code+=struct.pack('<IIII',0x20050000,0x2004f600,0x20006a54,0x0801d9d7)
    require(raw[reset:reset+len(reset_code)]==reset_code)
    require(raw[scheduler:scheduler+len(scheduler_code)]==scheduler_code)
    verify_msp(raw)
    tap=slot-app+6+3*0x274
    require(raw[tap:tap+6]==bytes.fromhex('0bf080')+BASE.to_bytes(3,'big'))
    start=slot-app+6+3*BASE
    require(raw[start-3:start]==bytes(3))
    require(raw[start:start+3*len(dsp)]==b''.join(x.to_bytes(3,'big') for x in dsp))
    require(bytes.fromhex('0b2402010202100180bb0009058205c400010000') in raw[arm-app:entry-app])
verify(packet)
out=Path('../../outputs/Tracks4486-Audio-A15').resolve()
out.mkdir(exist_ok=True,parents=True)
name='Tracks4486-Audio-A15-EXPERIMENTAL.syx'
with TemporaryDirectory(dir=out) as t:
    f=Path(t)/name
    f.write_bytes(packet)
    verify(f.read_bytes())
    if (out/name).exists():require((out/name).read_bytes()==packet)
    else:os.replace(f,out/name)
verify((out/name).read_bytes())
report.update(file=name,sysex_sha256=hashlib.sha256(packet).hexdigest(),sysex_bytes=len(packet),
              ram_reservation='above relocated app MSP; startup and stack margin require hardware verification',
              release_status='Engineering build only. Not cleared for installation.')
(out/'build.json').write_text(json.dumps(report,indent=2)+'\n')
print(out/name,report['sysex_sha256'],len(packet))
