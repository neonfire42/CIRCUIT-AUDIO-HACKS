from probe import here,TemporaryDirectory,Path,shutil,change,subprocess,sys
import package_monitor
with TemporaryDirectory() as tmp:
    base=Path(tmp);w=base/'work'
    for folder in ('a16','a17','observe','live/clock','probe'):
        shutil.copytree(here.parent/folder,w/folder,ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copytree(here.parent.parent/'github-v1/usb-audio/template',base/'outputs/Tracks4486-Audio-A16')
    for name in ('build.py','verify_target.py'):
        f=w/'a17'/name
        f.write_text(f.read_text().replace('0x40+int(str(revision),16)','0x7c').replace("f'UA{revision:04d}'","'UA0042'"))
    change(w/'a17/verify_target.py','extra_commands=(86,)','extra_commands=(86,87)')
    change(w/'a16/runtime.c','unsigned status4486(uint8_t *p,unsigned command){',(here/'dma_status.h').read_text()+'\nunsigned status4486(uint8_t *p,unsigned command){\n if(command==87)return dma_snapshot(p);')
    import dma_patch;dma_patch.apply(w)
    subprocess.run([sys.executable,'-B',str(w/'a17/build.py'),'--direct36'],cwd=base,check=True)
    src=base/'outputs/Tracks4486-Audio-A36'
    script=(here/'package_monitor.py').read_text().replace('UA0039','UA0042').replace('23 79','23 7C').replace('0x79','0x7c').replace("'78','79'","'78','79','7a','7b','7c'").replace("v==='79'","v==='7c'").replace('Circuit-Input-Monitor','Circuit-DMA-Split').replace('InputMonitor','DMASplit').replace('Input Monitor','DMA Split')
    script=script[:script.index('    page=out.read_text()')]+'''    page=out.read_text().replace('1.0.0-rc.2','DMA Split').replace('Stereo recording','Experimental DMA recording')
    page=page.replace('function readDiagnostic(', (here/'dma_status.js').read_text()+'\\nfunction readDiagnostic(')
    page=page.replace('log(await readDiagnostic(85,', "log(await readDiagnostic(87,decodeDma,'DMA settings')); log(await readDiagnostic(85,")
    page=page.replace('Read audio status and DSP timing','Read DMA settings and audio status')
    page=page.replace('Computer playback into the unit is not included.', 'Click Read DMA settings and audio status, then save the log. Start recording with a pattern playing and software monitoring off. Check DMA status again after 15 seconds. This is an experimental hardware test.')
'''+script[script.index('    out.write_text(page)'):]
    exec(script)
    package(src)
