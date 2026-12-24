from pathlib import Path
import hashlib,gzip,base64,re,sys
root=Path(sys.argv[1]); stock=(root/'work/probe/Tracks4486-Stock.syx').read_bytes(); packet=Path('/tmp/ua81-candidate.syx').read_bytes(); template=Path(sys.argv[2]).read_text()
assert hashlib.sha256(stock).hexdigest()=='bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd'
assert len(packet)>=len(stock)
patch=bytearray(packet)
for i in range(len(stock)-44):patch[i]^=stock[i]
for i in range(1,45):patch[-i]^=stock[-i]
encoded=base64.b64encode(gzip.compress(patch,mtime=0)).decode()
page,n=re.subn(r"atob\('[A-Za-z0-9+/=]+'\)",lambda m:"atob('"+encoded+"')",template,count=1);assert n==1
page=re.sub(r"const approvedDigest = '[0-9a-f]+'",f"const approvedDigest = '{hashlib.sha256(packet).hexdigest()}'",page)
page=re.sub(r'bytes.length!==\d+',f'bytes.length!=={len(packet)}',page).replace('data[15]===0x37','data[15]===0x38').replace('12,347 messages',f'{packet.count(247):,} messages').replace('Duplex Adaptive UA0080','Duplex Baseline Recovery UA0081')
page=re.sub(r'const messageCount = \d+;',f'const messageCount = {packet.count(247)};',page)
check=bytearray(gzip.decompress(base64.b64decode(encoded)))
for i in range(len(stock)-44):check[i]^=stock[i]
for i in range(1,45):check[-i]^=stock[-i]
assert check==packet
Path('/mnt/data/Circuit-Duplex-Baseline-UA0081.html').write_text(page)
print('Installer patch round trip passed:',len(packet),packet.count(247),hashlib.sha256(packet).hexdigest())
