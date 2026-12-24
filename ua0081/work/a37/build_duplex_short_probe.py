from probe import here,TemporaryDirectory,Path,shutil,change,subprocess,sys
import package_monitor
with TemporaryDirectory() as tmp:
    base=Path(tmp);w=base/'work'
    for folder in ('observe','live/clock','probe'):
        shutil.copytree(here.parent/folder,w/folder,ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copytree(here.parent.parent/'github-v1/usb-audio/template',base/'outputs/Tracks4486-Audio-A16')
    import duplex_patch;duplex_patch.apply(w)
    import burst_patch;burst_patch.apply(w)
    import tx_patch;tx_patch.apply(w)
    import tx_timing_patch;tx_timing_patch.apply(w)
    import tx_poll_patch;tx_poll_patch.apply(w)
    import tx_commit_patch;tx_commit_patch.apply(w)
    import duplex_rx_patch;duplex_rx_patch.apply(w, align_reply=True, mismatch_bytes=True, repair_first_word=True)
    import rx_guard_patch;rx_guard_patch.apply(w)
    import rx_retry_patch;rx_retry_patch.apply(w)
    import rx_handoff_patch;rx_handoff_patch.apply(w)
    import rx_prefix_patch;rx_prefix_patch.apply(w)
    import rx_short_probe_patch;rx_short_probe_patch.apply(w)
    for name in ('build.py','verify_target.py'):
        f=w/'a17'/name
        f.write_text(f.read_text().replace('0x40+int(str(revision),16)','0x3f').replace("f'UA{revision:04d}'","'UA0060'"))
    change(w/'a17/verify_target.py','extra_commands=(86,)','extra_commands=(86,87,88,89,90,91)')
    change(w/'a16/runtime.c','unsigned status4486(uint8_t *p,unsigned command){',(here/'tx_status.h').read_text()+(here/'dma_mismatch_status.h').read_text().replace('p[4]=87','p[4]=89').replace('s->dma','s->rx_dma') +rx_retry_patch.STATUS+rx_prefix_patch.STATUS+'\nunsigned status4486(uint8_t *p,unsigned command){\n if(command==91)return rx_prefix_status(p);\n if(command==90)return rx_guard_status(p);\n if(command==89)return dma_snapshot(p);\n if(command==88)return tx_timing_status(p);\n if(command==87)return pb_snapshot(p);')

    import os;os.environ['PYTHONPATH']=str(w/'a37')
    subprocess.run([sys.executable,'-B',str(w/'a17/build.py'),'--direct36'],cwd=base,check=True)
    src=base/'outputs/Tracks4486-Audio-A36'
    script=(here/'package_monitor.py').read_text().replace('UA0039','UA0060').replace('23 79','23 3F').replace('0x79','0x3f').replace("'78','79'","'78','79','7a','7b','3f'").replace("v==='79'","v==='3f'").replace('Circuit-Input-Monitor','Circuit-Duplex-DMA-Short-Probe').replace('InputMonitor','DuplexDMAShortProbe').replace('Input Monitor','Duplex DMA Short Probe')
    script=script[:script.index('    page=out.read_text()')]+'''    page=out.read_text().replace('1.0.0-rc.2','Duplex DMA Short Probe').replace('Stereo recording','Experimental stereo playback and recording')
    page=page.replace('function readDiagnostic(', (here/'tx_status.js').read_text()+(here/'tx_poll.js').read_text()+(here/'rx_prefix.js').read_text().replace('no divergent completed DMA reply sampled','short probe did not capture a reply').replace('offset 0–9 (of 117)','offset 0–9 (out of 12 minus offset)')+(here/'rx_retry.js').read_text().replace('addressed first word changed','in-transaction first word disagreed with addressed read').replace('reference/before/after','reference/addressed/in-transaction')+(here/'dma_mismatch_status.js').read_text().replace('66,87,5','66,89,5').replace("return 'DMA '","return 'Capture DMA probe '").replace("'unexpected hardware configuration'","'unexpected hardware configuration','in-transaction first word mismatch'")+'\\nfunction readDiagnostic(')
    page=page.replace('log(await readDiagnostic(85,', "log(await readDiagnostic(87,decodePlayback,'playback')); log(await readDiagnostic(88,decodeTxTiming,'playback DMA timing')); log(await readDiagnostic(89,decodeDma,'capture DMA')); log(await readDiagnostic(90,decodeRxGuard,'capture slot check')); log(await readDiagnostic(91,decodeRxPrefix,'capture DMA prefix')); log(await readDiagnostic(85,")
    page=page.replace('Read audio status and DSP timing','Read playback and audio status')
    start=page.index('<h2>3. Record your mix')
    end=page.index('<p>If verification fails',start)
    page=page[:start]+'<h2>3. Test playback and recording</h2><p>Turn down the volume and disable software monitoring to avoid a feedback loop. In VCV Rack, select Core Audio and <strong>Circuit Trk</strong> at 48 kHz. Patch a quiet signal to TO DEVICE 1, then 2. Listen on the Circuit Tracks headphones with Input 1 and Input 2 unmuted.</p><p>USB playback is designed to replace both analog inputs while the output stream is open. Close the stream to restore analog input. Test recording separately using Circuit Trk as your stereo input. During each test, click Read playback and audio status and save the log.</p>'+page[end:]
    assert 'DMA status' not in page and '0x3f' in page
'''+script[script.index('    out.write_text(page)'):]
    exec(script)
    package(src)
