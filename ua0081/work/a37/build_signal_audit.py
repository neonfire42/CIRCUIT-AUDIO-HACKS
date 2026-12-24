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
    import workload_patch;workload_patch.apply(w)
    import lifecycle_patch;lifecycle_patch.apply(w)
    import queue_patch;queue_patch.apply(w)
    import recovery_patch;recovery_patch.apply(w)
    import signal_patch;signal_patch.apply(w)
    for name in ('build.py','verify_target.py'):
        f=w/'a17'/name
        f.write_text(f.read_text().replace('0x40+int(str(revision),16)','0x34').replace("f'UA{revision:04d}'","'UA0077'"))
    change(w/'a17/verify_target.py','extra_commands=(86,)','extra_commands=(86,87,88,92,93,94,95,97,98,99)')
    change(w/'a16/runtime.c','unsigned status4486(uint8_t *p,unsigned command){',(here/'tx_status.h').read_text()+workload_patch.STATUS+lifecycle_patch.STATUS+queue_patch.STATUS+signal_patch.STATUS+'\nunsigned status4486(uint8_t *p,unsigned command){\n if(command==99)return signal_status(p);\n if(command==98)return queue_status(p);\n if(command==97)return lifecycle_status(p);\n if(command>=92&&command<=95){State *s=bound_state();return s?workload_status(s,p,command):0;}\n if(command==88)return tx_timing_status(p);\n if(command==87)return pb_snapshot(p);')

    import os;os.environ['PYTHONPATH']=str(w/'a37')
    subprocess.run([sys.executable,'-B',str(w/'a17/build.py'),'--direct36'],cwd=base,check=True)
    src=base/'outputs/Tracks4486-Audio-A36'
    script=(here/'package_monitor.py').read_text().replace('UA0039','UA0077').replace('23 79','23 34').replace('0x79','0x34').replace("'78','79'","'78','79','7a','7b','34'").replace("v==='79'","v==='34'").replace('Circuit-Input-Monitor','Circuit-Duplex-Signal-Audit').replace('InputMonitor','DuplexSignalAudit').replace('Input Monitor','Duplex Signal Audit')
    script=script[:script.index('    page=out.read_text()')]+'''    page=out.read_text().replace('1.0.0-rc.2','Duplex Signal Audit').replace('Stereo recording','Experimental stereo playback and recording')
    page=page.replace('function readDiagnostic(', (here/'tx_status.js').read_text()+(here/'tx_poll.js').read_text()+'\\nfunction readDiagnostic(')
    page=page.replace('log(await readDiagnostic(85,', "log(await readDiagnostic(87,decodePlayback,'playback')); log(await readDiagnostic(88,decodeTxTiming,'playback DMA timing')); log(await readDiagnostic(85,")
    page=page.replace('Read audio status and DSP timing','Read playback and audio status')
    start=page.index('<h2>3. Record your mix')
    end=page.index('<p>If verification fails',start)
    page=page[:start]+'<h2>3. Test playback and recording</h2><p>Turn down the volume and disable software monitoring to avoid a feedback loop. In VCV Rack, select Core Audio and <strong>Circuit Trk</strong> at 48 kHz. Patch a quiet signal to TO DEVICE 1, then 2. Listen on the Circuit Tracks headphones with Input 1 and Input 2 unmuted.</p><p>USB playback is designed to replace both analog inputs while the output stream is open. Close the stream to restore analog input. Test recording separately using Circuit Trk as your stereo input. During each test, click Read playback and audio status and save the log.</p>'+page[end:]
    reference=(here.parent.parent/'outputs/DuplexTXDMA-Commit/Circuit-Duplex-Baseline.html').read_text()
    start=page.index('<h2>3. Test playback and recording')
    end=page.index('</section>',start)
    guide=reference[reference.index('<h2>Compare audio modes'):reference.index('</section>',reference.index('<h2>Compare audio modes'))]
    first=guide.index('<p>')
    last=guide.index('<label')
    guide=guide[:first]+'<p>Keep the same 120 BPM pattern, recording stream, and quiet playback signal running for all modes. Disable software monitoring. The device switches which DSP audio paths run while keeping USB connected.</p>'+guide[last:]
    guide=guide.replace('The test checks which streams are open and whether audio blocks advanced.','The test checks which DSP paths advanced.')
    page=page[:start]+guide+page[end:]
    page=page.replace('if (!(messages&&verifiedBoot&&!transfer&&!reconnecting))','if (measuringPhase||!(messages&&verifiedBoot&&!transfer&&!reconnecting))')
    index=page.rindex('</script>')
    page=page[:index]+(here/'signal_queue.js').read_text()+chr(10)+page[index:]
    assert 'DMA status' not in page and '0x34' in page
'''+script[script.index('    out.write_text(page)'):]
    exec(script)
    package(src)
