import json,hashlib,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
def package(src):
    m=json.loads((src/'build.json').read_text())
    data=(src/m['file']).read_bytes()
    h=hashlib.sha256(data).hexdigest()
    assert m['version_marker']=='UA0039' and m['identity_reply'].endswith('23 79 F7')
    assert h==m['sysex_sha256'] and len(data)==m['sysex_bytes']
    old='6fd4b321082989035d6f4edcc16c05d62a9ff38406316c0f8a2ccac9cf7435c5'
    out=src/'Circuit-Input-Monitor.html'
    gen=root/'work/package_installer.py'
    code=gen.read_text().replace("root/'outputs/Tracks4486-RenameFix'",repr(src)).replace('PosixPath(', 'Path(').replace(old,h).replace('518585',str(len(data))).replace("root/'github-v1/Circuit-Tracks-USB-Audio.html'","src/'Circuit-Input-Monitor.html'")
    exec(compile(code,str(gen),'exec'),{'__file__':str(gen)})
    page=out.read_text().replace('1.0.0-rc.2','Input Monitor').replace('Stereo recording','Experimental diagnostic').replace('Record your mix','Test each analog input').replace('Computer playback into the unit is not included.', 'Disable software monitoring. Stop the sequencer. Record silence, then a low-level external signal on Input 1 alone, then Input 2 alone. Mute the source before moving the cable. This diagnostic replaces USB mix recording until you reinstall the release. USB playback is not enabled.')
    out.write_text(page)
    assert '0x79' in page and '1.0.0-rc.2' not in page
    test=(root/'work/test_installer.cjs').read_text().replace('github-v1/Circuit-Tracks-USB-Audio.html',str(out)).replace('outputs/Tracks4486-RenameFix/Tracks4486-Audio-A36-EXPERIMENTAL.syx',str(src/m['file'])).replace(old[:8],h[:8]).replace('11787',str(m['sysex_messages']))
    test+="""
const identity=new Function(script.split('const get = id')[0]+'; return readIdentity')();
for(const v of ['76','78','79'])assert.equal(identity(Buffer.from('f07e00060200202901640000010123'+v+'f7','hex')).marker,v==='79');
"""
    subprocess.run(['node','-e',test],cwd=root,check=True)
    dest=root/'outputs/InputMonitor'
    dest.mkdir(exist_ok=True)
    (dest/out.name).write_text(page)
    print(h, m['sysex_messages'])
