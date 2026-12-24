from pathlib import Path
from base64 import b64encode
from hashlib import sha256
root=Path(__file__).resolve().parents[1]
src=root/'outputs/Tracks4486-Named'
data=next(src.glob('*.syx')).read_bytes()
assert sha256(data).hexdigest()=='59bcde8306fb07d209f7bc774e621b7b7b8bf40affbc8adef093a6601d1f66d5'
s=(root/'github-v1/Circuit-Tracks-USB-Audio.html').read_text()
s=s[:s.index('<h2>1. Select')]+'''<h2>1. Connect your Circuit Tracks</h2>
<p id="file" role="status">Checking included firmware…</p>
'''+s[s.index('<p>Close MIDI'):]
s=s.replace('Click Identify and allow MIDI access.', 'Allow MIDI access when prompted.').replace('<p>Click Install once.', '<h2>2. Install USB Audio</h2><p>Click Install once.')
s=s.replace('<button id="identify">Identify Circuit Tracks</button>','<button id="identify" hidden>Identify Circuit Tracks</button>').replace('<button id="audioStatus">Read audio status and DSP timing</button>','').replace('Install USB Audio 1.0.0-rc.1</button>', 'Install USB Audio</button>').replace('<pre id="log"', '<details><summary>Diagnostics</summary><button id="audioStatus">Read audio status</button><pre id="log"').replace('Save transfer log</button>','Save transfer log</button></details>')
s=s.replace("'image','file'","'file'").replace('ui.image.disabled=true;','').replace('ui.image.disabled=!!transfer||reconnecting;','')
s=s[:s.index('async function prepare(')]+'''async function loadFirmware(){
  try {
    const bytes=Uint8Array.from(atob("'''+b64encode(data).decode()+'''"),c=>c.charCodeAt(0));
'''+s[s.index('    if (Array.from(new Uint8Array(await crypto.subtle.digest'):]
s=s.replace('    if (version!==fileVersion) return;','').replace('if(version===fileVersion)ui.file.textContent=error.message;', 'ui.file.textContent="Installer check failed. "+error.message;').replace('USB Audio 1.0.0-rc.1 verified. 11,787 messages.', 'Included firmware verified. Ready to install.')
s=s.replace('fileVersion=0','starting=false').replace('messages&&verifiedBoot&&!transfer&&!reconnecting','messages&&!starting&&!transfer&&!reconnecting').replace('!!transfer||reconnecting','!!transfer||reconnecting||starting')
s=s.replace('verifiedBoot=false;controls();ui.identify.disabled=ui.audioStatus.disabled=true;', 'starting=true;verifiedBoot=false;controls();ui.device.textContent="Checking bootloader…";').replace('    const transferImage=messages;', '    starting=false;const transferImage=messages;').replace('    if (transfer) transfer.stop(error.message);','    starting=false;ui.identify.hidden=false; if (transfer) transfer.stop(error.message);')
s=s.replace('transfer.start();','ui.identify.hidden=false;transfer.start();').replace('</script>\n</html>', 'const startup=loadFirmware();\n</script>\n</html>')
assert 'ui.image' not in s and 'const startup=' in s and 'type="file"' not in s
(src/'Circuit-Tracks-USB-Audio-Offline.html').write_text(s)
s=s.replace('if(identity.marker&&!identity.bootloader){',r'if(identity.marker&&!identity.bootloader&&/\bcircuit trk(?!\s+\d)\b/i.test(input.name)){').replace('identity.marker?\'USB Audio',r"identity.marker&&/\bcircuit trk(?!\s+\d)\b/i.test(input.name)?'USB Audio").replace('marker absent.', 'renamed device unverified.')
s=s.replace('ui.audioStatus.disabled=ui.identify.disabled=true;', 'ui.flash.disabled=ui.audioStatus.disabled=ui.identify.disabled=true;').replace('controls();ui.identify.disabled=true;', 'controls();ui.flash.disabled=ui.identify.disabled=true;')
(src/'Circuit-Tracks-USB-Audio-Offline.html').write_text(s)
