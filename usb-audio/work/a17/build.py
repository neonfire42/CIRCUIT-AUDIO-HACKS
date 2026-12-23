"""Package the verified A17 engineering image and its local transfer page."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import os

from verify_target import assemble_verified

ROOT=Path(__file__).resolve().parents[2]


def transfer_page(digest,size,count,revision,burst_probe=False):
    a16=ROOT/'template'
    baseline=json.loads((a16/'build.json').read_text())
    page=(a16/'Tracks4486-A16-Transfer.html').read_text()
    marker=(0x78 if revision==36 else 0x40+int(str(revision),16))
    port_versions="1[0-9]|2[01]" if revision>=21 else "1[0-9]|20" if revision==20 else f"1[0-{revision-10}]"
    for old,new in (
        ('A16',f'A{revision}'),('0x56};',f'0x{marker:x}}};'),('1[0-6]',port_versions),
        (baseline['sysex_sha256'],digest),(str(baseline['sysex_bytes']),str(size)),
        (str(baseline['sysex_messages']),str(count)),(f"{baseline['sysex_messages']:,}",f'{count:,}'),
    ):
        if old!=new:
            assert old in page
            page=page.replace(old,new)
    new_decoder="""function decodeHealth(data) {
  if (data.length!==34 || ![240,125,67,66,86,1].every((byte,i)=>byte===data[i]) ||
      data[33]!==247 || data.subarray(1,33).some(byte=>byte>127) ||
      [12,17,22,27,32].some(i=>data[i]>15)) return null;
  const metrics=Array.from({length:5},(_,i)=>data.subarray(8+5*i,13+5*i)
    .reduce((value,byte,shift)=>value+byte*128**shift,0));
  const [ringFull,checks,blocks,busy,padded]=metrics;
  return [
    'DSP preflight: '+(data[7]===108?'complete':data[7]===127?'blocked':data[7]+'/108'),
    'Capture checkpoints (attempts, blocks, busy): '+[checks,blocks,busy].join(', '),
    'Capture runs with observed DSP ring overflow: '+ringFull,
    'Silence frames added after priming: '+padded
  ].join('\\n');
}

"""
    if burst_probe:
        new_decoder=new_decoder.replace("    'DSP preflight:", """    'Burst comparison: '+['waiting for varying audio','matched one block','mismatch, original audio retained','transfer incomplete'][(data[6]>>4)&3],
    'DSP preflight:""")
    if revision in (27,30,31,32,33,34,35,36):
        for old,new in [('!==34','!==39'),('data[33]','data[38]'),('subarray(1,33)','subarray(1,38)'),('22,27,32]','22,27,32,37]'),('length:5','length:6'),('busy,padded]','busy,padded,splitBlocks]'),("    'DSP preflight:", "    'Split blocks completed: '+splitBlocks,\n    'DSP preflight:")]:
            assert old in new_decoder
            new_decoder=new_decoder.replace(old,new)
    find='function readDiagnostic(command,decode,label) {'
    assert page.count(find)==1
    page=page.replace(find,new_decoder+find)
    old="    if (identity.marker) log(await readDiagnostic(85,decodeTiming,'DSP timing'));"
    new="""    if (identity.marker) {
      log(await readDiagnostic(85,decodeTiming,'DSP timing'));
      log(await readDiagnostic(86,decodeHealth,'Capture health'));
    }"""
    assert page.count(old)==1
    page=page.replace(old,new)
    if revision>=19:
        assert "data.length!==49" in page and "data[48]!==247" in page
        page=page.replace("data.length!==49","data.length!==59")
        page=page.replace("66,85,1]","66,85,2]")
        page=page.replace("data[7]>5","data[7]>12")
        page=page.replace("data[48]!==247","data[58]!==247")
        page=page.replace("subarray(1,48)","subarray(1,58)")
        page=page.replace("[12,17,22,27,32,37,42,47]","[12,17,22,27,32,37,42,47,52,57]")
        page=page.replace("length:8","length:10")
        page=page.replace("clockCycles,clockMs,cr2]","clockCycles,clockMs,cr2,status,detail]")
        page=page.replace(
            "'SPI exchange failed','SPI idle wait failed'",
            "'SPI exchange failed','SPI idle wait failed','SPI deadline','SPI poll limit',"
            "'SPI overrun','SPI mode fault','SPI frame error','unexpected SPI RX','SPI fence deadline'")
        point="  if (blocks && data[7]!==1) {"
        assert page.count(point)==1
        details="""  if (detail) {
    const stage=['','address','reply','idle fence'][detail&255];
    lines.push('SPI failure stage: '+stage+'; SR 0x'+status.toString(16)+
      '; bytes sent/received: '+((detail>>>8)&255)+'/'+((detail>>>16)&255));
  }
"""
        page=page.replace(point,details+point)
    if revision>=20:
        for old,new in (
            ("data.length!==59","data.length!==64"),("66,85,2]","66,85,3]"),
            ("data[58]!==247","data[63]!==247"),("subarray(1,58)","subarray(1,63)"),
            ("[12,17,22,27,32,37,42,47,52,57]","[12,17,22,27,32,37,42,47,52,57,62]"),
            ("length:10","length:11"),("cr2,status,detail]","cr2,status,detail,recovered]"),
        ):
            if old!=new:
                assert old in page
                page=page.replace(old,new)
        point="  if (detail) {"
        assert page.count(point)==1
        page=page.replace(point,"  lines.push('SPI idle waits recovered: '+recovered);\n"+point)
    if revision>=21:
        mean_line='    const mean=Number((BigInt(high)<<32n)+BigInt(low))/blocks;'
        assert page.count(mean_line)==1
        page=page.replace(mean_line,mean_line+"""
    if (clockMs && clockCycles && mean>0) {
      const readUs=mean*clockMs*1000/clockCycles;
      const budgetUs=32*1e6/48000;
      lines.push('Mean read uses '+(100*readUs/budgetUs).toFixed(1)+
        '% of the 666.7 µs available per 32 frames.');
      if (readUs>=budgetUs) lines.push('Reads alone exhaust the audio budget. Check DSP transfer speed.');
      if (blocks<100) lines.push('Short timing sample. Sustained throughput is unverified.');
    }""")
        page=page.replace('2[01]))/i',r'2[01]))\b/i')
        assert r'2[01]))\b/i' in page and f'data[15]===0x{marker:x}' in page
    if revision>=22:
        page=page.replace('2[01]))','2[0-9]|3[0123456]))' if revision==36 else '2[0-9]|3[012345]))' if revision==35 else '2[0-9]|3[01234]))' if revision==34 else '2[0-9]|3[0123]))' if revision==33 else '2[0-9]|3[012]))' if revision==32 else '2[0-9]|3[01]))' if revision==31 else '2[0-9]|30))' if revision==30 else '2[0123456789]))' if revision==29 else '2[012345678]))' if revision==28 else '2[01234567]))' if revision==27 else '2[0123456]))' if revision==26 else '2[012345]))' if revision==25 else '2[01234]))' if revision==24 else '2[0123]))' if revision==23 else '2[012]))').replace('matched one block','matched, continuous burst enabled')
        assert f'data[15]===0x{marker:x}' in page and 'continuous burst enabled' in page
    if revision>=25:
        clock=Path(__file__).with_name('clock_monitor.js').read_text()
        page=page.replace('async function closePorts() {',clock+'\nasync function closePorts() {\n  clockAbort.abort(); clockAbort=new AbortController();')
        page=page.replace('verifiedBoot=identity.bootloader;', 'verifiedBoot=identity.bootloader;\n    if(identity.marker) watchClock(input);')
        assert 'watchClock(input)' in page and 'clockAbort.abort()' in page
    if revision>=27:
        # Reuse the identified port for status so clock collection continues.
        page=page.replace("async function identify() {","async function identify(reuse=false) {")
        page=page.replace("  await closePorts();\n  const tracks", """  if(!reuse||!input||!output||input.state!=='connected'||output.state!=='connected'){
  await closePorts();
  const tracks""")
        page=page.replace("await Promise.all([input.open(),output.open()]);","await Promise.all([input.open(),output.open()]);\n  }")
        page=page.replace("const identity=await identify();\n    if(identity.bootloader)", "const identity=await identify(true);\n    if(identity.bootloader)")
        page=page.replace("if (identity.marker) {\n      log(await readDiagnostic", "if (identity.marker) {\n      watchClock(input);\n      log(await readDiagnostic")
        page=page.replace("finally {await closePorts();controls();}", "finally {controls();}")
        page=page.replace("function watchClock(port) {","let clockPort;\nfunction watchClock(port) {\n  if(clockPort===port)return; clockPort=port;")
        page=page.replace("clockAbort.abort();", "clockPort=null;clockAbort.abort();")
        page=page.replace("gaps.length===192","gaps.length===48").replace("480000/(now-first)","120000/(now-first)").replace("[19,96,172,191]","[4,24,43,47]")
        assert "identify(true)" in page and "if(!reuse||" in page and page.count("watchClock(input);")==2
    if revision>=30:
        page=page.replace("Split blocks completed","Optional checkpoints deferred").replace("splitBlocks","deferredChecks")
        page=page.replace("let first, previous, gaps=[];", "let first, previous, gaps=[], ccCount=0;")
        page=page.replace("if (event.data.length!==1) return;", "if(event.data.length===3 && (event.data[0]&240)===176) ccCount++; if (event.data.length!==1) return;")
        page=page.replace("const sorted=gaps.slice()", "log('MIDI CC messages during clock window: '+ccCount); ccCount=0; const sorted=gaps.slice()")
        page=page.replace("first=undefined;gaps=[];", "first=undefined;gaps=[];ccCount=0;")
    if revision>=29:
        page=page.replace("mismatch, original audio retained","mismatch, capture halted until reboot").replace("matched, continuous burst enabled","matched, A26 word boundaries enabled")
    if revision in (32,33,34,35,36):
        helper=Path(__file__).with_name(f'reconnect{min(33,revision)}.js').read_text()
        if revision>=34: helper=helper.replace('A33',f'A{revision}').replace('trk 33',f'trk {revision}')
        page=page.replace("function controls() {",helper+"\nfunction controls() {")
        page=page.replace("disabled=!!transfer;", "disabled=!!transfer||reconnecting;")
        page=page.replace("complete:reason=>{clearTimeout(timeout);transfer=null;ui.device.textContent=reason;log(reason);void closePorts();controls();}", "complete:reason=>void finish32(reason,transferImage.length)")
        page=page.replace(f"Wait for reboot, then identify again to verify the A{revision} marker.",f"Waiting for automatic A{revision} verification.")
        assert 'finish32(reason,transferImage.length)' in page
    return page.replace('(tracks|trk ', '(tracks|trk|trk ')


def main():
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument('--low-overhead',action='store_true')
    parser.add_argument('--spi-diagnostic',action='store_true')
    parser.add_argument('--fence-recheck',action='store_true')
    parser.add_argument('--progress-timeout',action='store_true')
    parser.add_argument('--check-only',action='store_true')
    parser.add_argument('--burst-probe',action='store_true')
    parser.add_argument('--stream-burst',action='store_true')
    parser.add_argument('--catchup',action='store_true')
    parser.add_argument('--lean',action='store_true')
    parser.add_argument('--yielding',action='store_true')
    parser.add_argument('--short-reply',action='store_true')
    parser.add_argument('--direct36',action='store_true')
    parser.add_argument('--margin35',action='store_true')
    parser.add_argument('--reserve34',action='store_true')
    parser.add_argument('--priority33',action='store_true')
    parser.add_argument('--yield32',action='store_true')
    parser.add_argument('--ready31',action='store_true')
    parser.add_argument('--paced',action='store_true')
    parser.add_argument('--guarded',action='store_true')
    parser.add_argument('--fifo',action='store_true')
    parser.add_argument('--split',action='store_true')
    opts=parser.parse_args()
    if opts.direct36: opts.priority33=True
    if opts.margin35: opts.reserve34=True
    if opts.reserve34: opts.priority33=True
    if opts.priority33: opts.yield32=True
    if opts.yield32: opts.paced=True
    if opts.ready31: opts.paced=True
    if opts.paced: opts.guarded=True
    if opts.guarded: opts.short_reply=True
    if opts.fifo: opts.yielding=True
    if opts.split: opts.short_reply=True
    if opts.short_reply: opts.yielding=True
    if opts.yielding: opts.lean=True
    if opts.lean and opts.catchup: parser.error('A24 disables A23 catch-up')
    if opts.lean: opts.stream_burst=True
    if opts.catchup: opts.stream_burst=True
    if opts.stream_burst:
        opts.progress_timeout=opts.burst_probe=True
    if opts.burst_probe and not opts.progress_timeout:
        parser.error('Burst comparison requires --progress-timeout')
    if opts.progress_timeout and not (opts.burst_probe or opts.check_only):
        parser.error('A21 release marker reserved for the burst diagnostic')
    revision=20 if opts.fence_recheck else 19 if opts.spi_diagnostic else 18 if opts.low_overhead else 17
    if opts.progress_timeout:
        revision=36 if opts.direct36 else 35 if opts.margin35 else 34 if opts.reserve34 else 33 if opts.priority33 else 32 if opts.yield32 else 31 if opts.ready31 else 30 if opts.paced else 29 if opts.guarded else 28 if opts.fifo else 27 if opts.split else 26 if opts.short_reply else 25 if opts.yielding else 24 if opts.lean else 23 if opts.catchup else 22 if opts.stream_burst else 21
    output=ROOT/'outputs'/f'Tracks4486-Audio-A{revision}'
    firmware=f'Tracks4486-Audio-A{revision}-EXPERIMENTAL.syx'
    transfer=f'Tracks4486-A{revision}-Transfer.html'
    packet,image,unpack=assemble_verified(low_overhead=opts.low_overhead,spi_diagnostic=opts.spi_diagnostic,
                                          fence_recheck=opts.fence_recheck,progress_timeout=opts.progress_timeout,
                                          burst_probe=opts.burst_probe,stream_burst=opts.stream_burst,catchup=opts.catchup,lean=opts.lean,yielding=opts.yielding,short_reply=opts.short_reply,direct36=opts.direct36,margin35=opts.margin35,reserve34=opts.reserve34,priority33=opts.priority33,yield32=opts.yield32,ready31=opts.ready31,paced=opts.paced,guarded=opts.guarded,fifo=opts.fifo,split=opts.split)
    digest=sha256(packet).hexdigest()
    messages=packet.count(247)
    page=transfer_page(digest,len(packet),messages,revision,opts.burst_probe)
    manifest=dict(file=firmware,sysex_sha256=digest,sysex_messages=messages,sysex_bytes=len(packet),
                  application_sha256=sha256(image).hexdigest(),usb_product_name='Circuit Trk',
                  usb_capture='48 kHz stereo PCM16',identity_reply=f'F0 7E 00 06 02 00 20 29 01 64 00 00 01 01 23 {(0x78 if revision==36 else 0x40+int(str(revision),16)):02X} F7',
                  health_query='F0 7D 43 41 56 F7',hardware_verified=False)
    if opts.check_only or opts.burst_probe:
        import re, subprocess
        scripts=re.findall(r'<script[^>]*>(.*?)</script>',page,re.S)
        assert len(scripts)==2
        subprocess.run(['node','--check'],input='\n'.join(scripts),text=True,check=True)
        test="""
const bytes = new Uint8Array(require('fs').readFileSync(0));
const assert = require('assert');
assert.strictEqual(require('crypto').createHash('sha256').update(bytes).digest('hex'), approvedDigest);
assert.strictEqual(splitImage(bytes).length,messageCount);
const id=Uint8Array.from(Buffer.from(process.argv[1].replaceAll(' ',''),'hex'));
assert.deepStrictEqual(readIdentity(id),{bootloader:false,marker:true});
id[15]--;
assert.strictEqual(readIdentity(id).marker,false);
id[8]=17;
assert.strictEqual(readIdentity(id).bootloader,true);
"""
        subprocess.run(['node','-e',scripts[0]+test,manifest['identity_reply']],input=packet,check=True)
        print('Installer checks passed in memory.')
        if opts.check_only:return
        assert image[0x1e8:0x1ee]==f'UA{38 if revision==36 else revision:04d}'.encode() and 'Burst comparison:' in page
        manifest.update(burst_probe=True,version_marker=f'UA{38 if revision==36 else revision:04d}',continuous_burst=opts.stream_burst,catchup=opts.catchup,lean=opts.lean,yielding=opts.yielding,short_reply=opts.short_reply,direct36=opts.direct36,margin35=opts.margin35,reserve34=opts.reserve34,priority33=opts.priority33,yield32=opts.yield32,ready31=opts.ready31,paced=opts.paced,guarded=opts.guarded,fifo=opts.fifo,split=opts.split)
    output.mkdir(exist_ok=True)
    with TemporaryDirectory(dir=output) as scratch:
        scratch=Path(scratch)
        path=scratch/firmware
        path.write_bytes(packet)
        assert sha256(path.read_bytes()).hexdigest()==digest
        assert unpack(path.read_bytes())==image
        (scratch/transfer).write_text(page)
        (scratch/'build.json').write_text(json.dumps(manifest,indent=2)+'\n')
        for file in (firmware,transfer,'build.json'):
            dest=output/file
            if dest.exists():
                assert dest.read_bytes()==(scratch/file).read_bytes()
            else:
                os.replace(scratch/file,dest)
    print(output/firmware,digest,messages)


if __name__=='__main__':
    main()
