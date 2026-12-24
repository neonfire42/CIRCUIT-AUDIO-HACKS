from probe import here,TemporaryDirectory,Path,shutil,change,subprocess,sys
import package_monitor
with TemporaryDirectory() as tmp:
    base=Path(tmp);w=base/'work'
    for folder in ('observe','live/clock','probe'):
        shutil.copytree(here.parent/folder,w/folder,ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copytree(here.parent.parent/'github-v1/usb-audio/template',base/'outputs/Tracks4486-Audio-A16')
    import duplex_patch;duplex_patch.apply(w)
    import burst_patch;burst_patch.apply(w)
    for name in ('build.py','verify_target.py'):
        f=w/'a17'/name
        f.write_text(f.read_text().replace('0x40+int(str(revision),16)','0x7f').replace("f'UA{revision:04d}'","'UA0045'"))
    change(w/'a17/verify_target.py','extra_commands=(86,)','extra_commands=(86,87)')
    change(w/'a16/runtime.c','unsigned status4486(uint8_t *p,unsigned command){',(here/'burst_status.h').read_text()+'\nunsigned status4486(uint8_t *p,unsigned command){\n if(command==87)return pb_snapshot(p);')

    import os;os.environ['PYTHONPATH']=str(w/'a37')
    subprocess.run([sys.executable,'-B',str(w/'a17/build.py'),'--direct36'],cwd=base,check=True)
    src=base/'outputs/Tracks4486-Audio-A36'
    script=(here/'package_monitor.py').read_text().replace('UA0039','UA0045').replace('23 79','23 7F').replace('0x79','0x7f').replace("'78','79'","'78','79','7a','7b','7f'").replace("v==='79'","v==='7f'").replace('Circuit-Input-Monitor','Circuit-Duplex-Burst').replace('InputMonitor','DuplexBurst').replace('Input Monitor','Duplex Burst')
    script=script[:script.index('    page=out.read_text()')]+'''    page=out.read_text().replace('1.0.0-rc.2','Duplex Burst').replace('Stereo recording','Experimental stereo playback and recording')
    page=page.replace('function readDiagnostic(', (here/'burst_status.js').read_text()+'\\nfunction readDiagnostic(')
    page=page.replace('log(await readDiagnostic(85,', "log(await readDiagnostic(87,decodePlayback,'playback')); log(await readDiagnostic(85,")
    page=page.replace('Read audio status and DSP timing','Read playback and audio status')
    start=page.index('<h2>3. Record your mix')
    end=page.index('<p>If verification fails',start)
    page=page[:start]+'<h2>3. Test playback and recording</h2><p>Turn down the volume and disable software monitoring to avoid a feedback loop. In VCV Rack, select Core Audio and <strong>Circuit Trk</strong> at 48 kHz. Patch a quiet signal to TO DEVICE 1, then 2. Listen on the Circuit Tracks headphones with Input 1 and Input 2 unmuted.</p><p>USB playback is designed to replace both analog inputs while the output stream is open. Close the stream to restore analog input. Test recording separately using Circuit Trk as your stereo input. During each test, click Read playback and audio status and save the log.</p>'+page[end:]
    assert 'DMA status' not in page and '0x7f' in page
'''+script[script.index('    out.write_text(page)'):]
    exec(script)
    package(src)
