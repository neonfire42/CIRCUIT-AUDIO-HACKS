from pathlib import Path
import gzip,base64,hashlib,html,re
root=Path(__file__).resolve().parents[1]
src=root/'outputs/Tracks4486-RenameFix'
stock=(root/'work/probe/Tracks4486-Stock.syx').read_bytes()
target=next(src.glob('*.syx')).read_bytes()
digest=lambda b:hashlib.sha256(b).hexdigest()
assert digest(stock)=='bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd'
assert digest(target)=='6fd4b321082989035d6f4edcc16c05d62a9ff38406316c0f8a2ccac9cf7435c5'
assert stock[-44:]==target[-44:]
base=stock[:-44]+bytes(len(target)-len(stock))+stock[-44:]
delta=base64.b64encode(gzip.compress(bytes(a^b for a,b in zip(base,target)),mtime=0)).decode()
page=next(src.glob('*Transfer.html')).read_text()
license=(root/'github-v1/LICENSE').read_text()
page=page[:page.index('<h1>')]+'''<h1>Circuit Tracks USB Audio</h1>
<p><strong>1.0.0-rc.2</strong> · Stereo recording · 48 kHz / 16-bit</p>
<p>Open this file in Chrome or Edge. This unofficial update can prevent startup or cause data loss. Back up your projects, packs and samples and have a stock recovery method ready.</p>
<section>
<h2>1. Download the official firmware</h2>
<p>Get Circuit Tracks 1.2.1 (build 4486) directly from Novation Components. <a href="https://components.novationmusic.com/api/v2/firmwares/168/file" target="_blank" rel="noopener noreferrer"><strong>circuittracks-firmware-4486.syx</strong></a></p>
<p>The full firmware list is at <a style="overflow-wrap:anywhere" href="https://components.novationmusic.com/api/v2/firmwares" target="_blank" rel="noopener noreferrer">https://components.novationmusic.com/api/v2/firmwares</a>. Look for product <code>circuit-tracks</code>.</p>
<p>Select the downloaded .syx file below. The installer verifies and patches it locally without uploading it.</p>
<label>Original firmware <input id="image" type="file" accept=".syx"></label>
<p id="file" role="status">Waiting for a .syx file.</p>
</section>
<section>
<h2>2. Connect and install</h2>
<p>Close MIDI apps. Connect one Circuit Tracks directly by USB. With power off, hold <strong>Scales + Preset + Note</strong> while powering on. Click Identify and allow MIDI access.</p>
<p>Click Install once. Press Play when prompted. Keep power and USB connected until reboot and verification finish.</p>
'''+page[page.index('<button id="identify"'):]
page=page.replace('<script id="protocol">','''<section>
<h2>3. Record your mix</h2>
<p>After verification, choose <strong>Circuit Trk</strong> as your stereo input and set the project to 48 kHz. Computer playback into the unit is not included.</p>
<p>If verification fails, identify the device again after reboot. Save the log if the problem persists. Use Novation Components for stock recovery if recognized. Recovery is not guaranteed.</p>
</section>
<details><summary>Credits and license</summary><pre>'''+html.escape(license)+'''</pre></details>
<script id="protocol">''')
page=page.replace('Circuit Tracks A36 transfer v2','Circuit Tracks USB Audio 1.0.0-rc.2').replace('Flash experimental A36','Install USB Audio 1.0.0-rc.2').replace('A26 word','word').replace('Tracks4486-A36-transfer-v2-log','Circuit-Tracks-USB-Audio-log').replace('A36','USB Audio 1.0.0-rc.2')
page=page.replace('Choose the verified USB Audio 1.0.0-rc.2 file.', 'Choose original firmware (.syx).')
start=page.index('    if(file.size')
end=page.index('    if (Array.from',start)
page=page[:start]+'''    ui.file.textContent='Checking original firmware…';
    if(file.size!==432961) throw Error('Select the original Circuit Tracks 1.2.1 build 4486 .syx file.');
    const bytes=await prepare(new Uint8Array(await file.arrayBuffer()));
'''+page[end:]
page=page.replace('ui.image.onchange=', '''async function prepare(stock) {
  const hash=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',stock)),b=>b.toString(16).padStart(2,'0')).join('');
  if(hash!=='STOCKHASH') throw Error('Wrong firmware. Use original Circuit Tracks 1.2.1 build 4486.');
  const patch=Uint8Array.from(atob('PATCHDATA'),c=>c.charCodeAt(0));
  const stream=new Blob([patch]).stream().pipeThrough(new DecompressionStream('gzip'));
  const bytes=new Uint8Array(await new Response(stream).arrayBuffer());
  if(bytes.length!==518585) throw Error('Damaged installer. Download it again.');
  for(let i=0;i<stock.length-44;i++) bytes[i]^=stock[i];
  for(let i=1;i<=44;i++) bytes[bytes.length-i]^=stock[stock.length-i];
  return bytes;
}
ui.image.onchange='''.replace('STOCKHASH',digest(stock)).replace('PATCHDATA',delta))
page=page.replace('!(messages&&verifiedBoot&&!transfer)','!(messages&&verifiedBoot&&!transfer&&!reconnecting)')
assert not re.search(r'\bA[0-9]+\b',page.replace(delta,''))
(root/'github-v1/Circuit-Tracks-USB-Audio.html').write_text(page)
