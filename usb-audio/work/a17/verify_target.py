"""Check ARM relocation and reserve the wider queue in memory. Emits no image."""
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'a16'))
from arm_layout import align,link,word
from packed import BASE,generate
from placement import plan,refs
from integration_hooks import apply_hooks,branch
from midi_hook import assemble_diagnostic
from replay import SLOTS
from startup import unpack
from checkpoints import APP,CALLS,verify

REGION_BASE=0x2004e700
REGION_END=0x2004fd48


def assemble_verified(*,low_overhead=False,spi_diagnostic=False,fence_recheck=False,progress_timeout=False,burst_probe=False,stream_burst=False,catchup=False,lean=False,yielding=False,short_reply=False,direct36=False,margin35=False,reserve34=False,priority33=False,yield32=False,ready31=False,paced=False,guarded=False,fifo=False,split=False):
    if direct36 and (not priority33 or reserve34): raise ValueError("A36 requires A33 scheduling")
    if margin35 and not reserve34: raise ValueError("A35 requires reserve scheduling")
    if reserve34 and not priority33: raise ValueError("A34 requires A33 scheduling")
    if priority33 and not yield32: raise ValueError("A33 requires A32 scheduling")
    if yield32 and (ready31 or not paced): raise ValueError("A32 requires A30 reader")
    if ready31 and not paced: raise ValueError("A31 requires pacing")
    if paced and not guarded: raise ValueError("A30 requires guarded reader")
    if guarded and (split or fifo or not short_reply): raise ValueError("A29 requires A26 reader")
    if fifo and (split or short_reply or not yielding): raise ValueError("FIFO needs A25 scheduling alone")
    if split and not short_reply: raise ValueError("A27 requires short replies")
    if short_reply and not yielding: raise ValueError("A26 requires A25 scheduling")
    if yielding and not lean: raise ValueError("A25 needs lean queue")
    if lean and (catchup or not stream_burst): raise ValueError("A24 needs burst without catch-up")
    if catchup and not stream_burst: raise ValueError("Catch-up requires burst")
    if stream_burst and not burst_probe: raise ValueError("A22 requires comparison")
    if burst_probe and not progress_timeout:
        raise ValueError("Burst comparison requires progress timeout")
    fence_recheck = fence_recheck or progress_timeout
    stock=(HERE.parent/'probe'/'base.bin').read_bytes()
    if progress_timeout:
        from ch_tools import ct_fw
        if not __debug__:
            raise RuntimeError("Build verification requires Python assertions")
        raw=(HERE.parent/'probe'/'Tracks4486-Stock.syx').read_bytes()
        if ct_fw.sha256(raw)!=ct_fw.STOCK_4486['syx_sha256']:
            raise ValueError("Expected official Circuit Tracks 1.2.1 build 4486")
        original=ct_fw.decode(raw)['image']
        if original!=stock or ct_fw.encode(original)!=raw:
            raise ValueError("Official SysEx and local stock image disagree")
        stock=original
    verify(stock)
    dsp=generate(SLOTS)
    assert BASE+len(dsp)<=0x4000
    stock_dsp=stock[0x1f6:0x1f6+3*0x2a5e]
    stock_words={int.from_bytes(stock_dsp[i:i+3],'big') for i in range(0,len(stock_dsp),3)}
    # A direct literal hit requires investigation. Indexed or derived
    # addresses can exist even when every literal comparison passes.
    assert stock_words.isdisjoint(range(0x3400,0x37f4))
    assert stock_words.isdisjoint(range(0x3d80,0x3e90))
    slot=align(APP+len(stock),16)
    arm=align(slot+6+3*(BASE+len(dsp)),16)
    with TemporaryDirectory() as temp:
        obj=Path(temp)/'capture.o'
        flags=['-DA18_LOW_OVERHEAD'] if low_overhead or spi_diagnostic or fence_recheck else []
        if spi_diagnostic or fence_recheck: flags.append('-DA19_SPI_DIAGNOSTIC')
        if fence_recheck: flags.append('-DA20_FENCE_RECHECK')
        if progress_timeout: flags.append('-DA21_PROGRESS_TIMEOUT')
        if burst_probe: flags.append('-DAUDIO_BURST_PROBE')
        if stream_burst: flags.append('-DAUDIO_STREAM_BURST')
        if catchup: flags.append('-DAUDIO_CATCHUP')
        if lean: flags.append('-DAUDIO_LEAN')
        if yielding: flags.append('-DAUDIO_YIELD')
        if short_reply: flags.append('-DAUDIO_SHORT_REPLY')
        if direct36: flags.append("-DAUDIO_DIRECT36")
        if margin35: flags.append("-DAUDIO_MARGIN35")
        if reserve34: flags.append("-DAUDIO_RESERVE34")
        if priority33: flags.append("-DAUDIO_PRIORITY33")
        if yield32: flags.append("-DAUDIO_YIELD32")
        if ready31: flags.append("-DAUDIO_READY31")
        if paced: flags.append("-DAUDIO_PACE30")
        if guarded: flags.extend(["-DAUDIO_GUARDED29","-mno-movt"])
        if fifo: flags.append("-DAUDIO_FIFO28")
        if split: flags.append('-DAUDIO_SPLIT')
        subprocess.run(['clang','-target','arm-none-eabi','-mcpu=cortex-m7','-mthumb',
                        '-ffreestanding','-O2' if guarded else '-Oz','-Wall','-Wextra','-Werror',
                        f'-DCAPTURE_SLOT={slot}', *flags, '-c',str(HERE/'target.c'),'-o',str(obj)],check=True)
        code,symbols,relocations=link(obj.read_bytes(),arm)
    assert (arm+len(code))<=0x8080000
    assert word(code,symbols['state_binding']-arm)==0
    state=word(code,symbols['state_bytes']-arm)
    assert REGION_BASE+state+8==REGION_END
    # The fixed stock heap ceiling and reporting boundary must remain valid.
    stock_limits=plan(stock,1856)
    heap=int(stock_limits['heap_limit'],16)
    assert REGION_BASE-heap>=4096
    assert REGION_END<=int(stock_limits['report_boundary'],16)
    assert not refs(unpack(stock),REGION_BASE,REGION_END)

    # Confirm all stock callbacks remain intact and each compiled shim calls
    # the original Thumb function before the capture checkpoint.
    min_ram=struct.pack('<I',REGION_BASE)
    for label in ('reset_msp4486','scheduler_msp4486'):
        offset=(symbols[label]&~1)-arm
        assert min_ram in code[offset:offset+40]
    for name,stock_fn in zip('abc',CALLS.values()):
        offset=(symbols[f'checkpoint_task_{name}4486']&~1)-arm
        assert code[offset:offset+2]==bytes.fromhex('10b5')
        assert struct.pack('<I',stock_fn|1) in code[offset:offset+32]
        if priority33:
            assert bytes.fromhex('2de90f50')+bytes([int(name=='c'),0x20]) in code[offset:offset+26]
        assert bytes.fromhex('bde80f50') in code[offset:offset+32]
    combined=bytearray(stock)
    combined.extend(b'\xff'*(slot-APP-len(combined)))
    combined.extend((BASE+len(dsp)).to_bytes(3,'big')+bytes(3))
    combined.extend(stock_dsp)
    combined.extend(bytes(3*(BASE-0x2a5e)))
    combined.extend(b''.join(word.to_bytes(3,'big') for word in dsp))
    combined.extend(b'\xff'*(arm-APP-len(combined)))
    combined.extend(code)
    checkpoints=[(site,original,f'checkpoint_task_{name}4486')
                 for name,(site,original) in zip('abc',CALLS.items())]
    image,changes,report=apply_hooks(stock,combined,slot,arm,code,symbols,BASE,dsp,checkpoints)
    patched=set()
    for hook in changes:
        patched.update(range(hook['offset'],hook['offset']+4))
    assert len(changes)==21
    assert all(a==b or i in patched for i,(a,b) in enumerate(zip(stock,image)))
    assert image[:0x1f0]==stock[:0x1f0]
    assert word(image,symbols['state_binding']-APP)==0
    assert report['dsp']['words']==BASE+len(dsp)
    print('Verified all 21 stock redirects and the wider DSP program in memory.')
    # Finish the application and SysEx round trip solely in private memory.
    # The updater, firmware file and device are untouched.
    diag=assemble_diagnostic(symbols['status4486'],extra_commands=(86,))
    assert diag['b']==stock
    image.extend(b'\xff'*(-len(image)%4))
    entry=APP+len(image)
    image.extend(diag['code'])
    assert APP+len(image)<=0x8080000
    assert image[0xeb94:0xeb98]==branch(0xeb94,0x0801ec54,True)
    image[0xeb94:0xeb98]=branch(0xeb94,entry,True)
    assert struct.unpack_from('<III',image,0x4b7b8)==(0x2d50,0x20003d04,0)
    struct.pack_into('<I',image,0x4b7b8,0x2d54)
    assert image[0xee18:0xee1e].hex()=='f07e7f0601f7'
    assert image[0xee20:0xee31].hex()=='f07e0006020020290164000001012306f7'
    revision=20 if fence_recheck else 19 if spi_diagnostic else 18 if low_overhead else 17
    expected_header=bytearray(stock[:0x1f0])
    if progress_timeout:
        revision=36 if direct36 else 35 if margin35 else 34 if reserve34 else 33 if priority33 else 32 if yield32 else 31 if ready31 else 30 if paced else 29 if guarded else 28 if fifo else 27 if split else 26 if short_reply else 25 if yielding else 24 if lean else 23 if catchup else 22 if stream_burst else 21
        # Circuit Hacks tools/verify_builds.py compares the entire 38-byte
        # version block. Reserve its last six bytes for unique audio builds.
        if image[0x1e8:0x1ee] != bytes(6):
            raise ValueError("Unexpected stock version marker")
        marker=f'UA{38 if revision==36 else revision:04d}'.encode('ascii')
        image[0x1e8:0x1ee]=expected_header[0x1e8:0x1ee]=marker
        assert image[0x1c8:0x1ee] != stock[0x1c8:0x1ee]
    image[0xee2f]=(0x78 if revision==36 else 0x40+int(str(revision),16))
    assert image[0x15a54:0x15a63]==b'Circuit Tracks\0'
    image[0x15a54:0x15a63]=b'Circuit Trk'.ljust(15, b'\0')
    struct.pack_into('<I',image,symbols['state_binding']-APP,REGION_BASE)
    if progress_timeout:
        packet=ct_fw.encode(bytes(image))
        if packet!=diag['syx'](image) or ct_fw.decode(packet)['image']!=image:
            raise ValueError("Circuit Hacks and local SysEx codecs disagree")
        print("Official 4486 verified. Both SysEx encoders agree byte for byte.")
    else:
        packet=diag['syx'](image)
    assert diag['unpack'](packet)==image
    assert len(packet.split(b'\xf7'))==2+(len(image)+31)//32+1
    assert image[:0x1f0]==expected_header
    print(f'In-memory A{revision} SysEx round trip passed ({packet.count(247)} messages).')
    print(f'{len(code)} ARM bytes, {relocations} relocations, {len(dsp)} DSP words')
    print(f'{state+8} RAM bytes, {REGION_BASE-heap} bytes between heap ceiling and MSP')
    print('Checkpoint targets and stack shims verified.')
    return bytes(packet),bytes(image),diag["unpack"]


if __name__=='__main__':
    assemble_verified(low_overhead=sys.argv[1:]==['--low-overhead'],
                      spi_diagnostic=sys.argv[1:]==['--spi-diagnostic'],
                      fence_recheck=sys.argv[1:]==['--fence-recheck'],
                      progress_timeout=sys.argv[1:]==['--progress-timeout'])
