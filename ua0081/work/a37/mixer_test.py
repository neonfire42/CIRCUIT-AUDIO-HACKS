from mixer_in import *
from trace import match
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'a17'))
from replay import SLOTS
from packed import generate,BASE as CAPTURE
assert PCM==SLOTS[-2] and CAPTURE+len(generate(SLOTS[:-2]))<=BASE
match(HOOK,'6df000 000ffd')
code=emit()
def run(x,y):
    a=0xabc123;sr=0x501234;pc=0;r={4:0x715efe,37:0x3fff};writes=[]
    for _ in range(600):
        op=code[pc];pc+=1
        if op==12:
            assert r=={4:0x715efe,37:0x3fff,21:y[CURSOR]}
            assert a==0xabc123 and sr==0x501234
            return writes
        if op==0:continue
        if op==0x200042:
            a|=r[4];sr=0;continue
        if op&0xffff81 in (0xc1e80,0xc1e81):
            n=(op>>1)&31
            a=(a>>n) if op&64 else (a<<n)&0xffffff
            sr=0;continue
        if op in (0x4c5d00,0x5c5d00):
            assert r[37]==1023 and 0x1000<=r[21]<0x1400
            writes.append((r[21],r[4] if op==0x4c5d00 else a))
            r[21]=0x1000+((r[21]+1)&1023)
            continue
        arg=code[pc];pc+=1
        if op==0x057039:x[arg]=sr
        elif op==0x05f039:sr=x[arg]
        elif op==0x547000:x[arg]=a
        elif op==0x54f000:a=x[arg]
        elif op==0x44f400:r[4]=arg
        elif op==0x447000:x[arg]=r[4]
        elif op==0x44f000:r[4]=x[arg]
        elif op==0x65f000:r[21]=x[arg]
        elif op==0x6df000:r[21]=y[arg]
        elif op==0x057025:x[arg]=r[37]
        elif op==0x05f425:r[37]=arg
        elif op==0x05f025:r[37]=x[arg]
        elif op==0xaf080:pc=arg-BASE
        elif op&0xffc0c0==0x0ac000:
            if bool(r[(op>>8)&63]&(1<<(op&31)))==bool(op&32):pc=arg-BASE
        else:raise AssertionError(hex(op))
    raise AssertionError('missing return')
def mailbox(samples):
    b=b''.join((v>>8).to_bytes(2,'big') for v in samples)+bytes(1)
    return {PCM+i//3:int.from_bytes(b[i:i+3],'big') for i in range(0,129,3)}
for off in range(0,1024,2):
    samples=[((i*733+off*53)&65535)<<8 for i in range(64)]
    x=mailbox(samples)
    x.update({MODE:ENABLE,READY:1})
    y={CURSOR:0x1000+off}
    addr=[0x1000+(off+i)%1024 for i in range(64)]
    assert run(x,y)==list(zip(addr,samples)) and x[READY]==0
    assert run(x,y)==list(zip(addr,[0]*64))
    x[MODE]=0
    before=x.copy();assert not run(x,y) and x==before
for bit in [0,*range(10,24)]:
    x={MODE:ENABLE,READY:1}
    assert not run(x,{CURSOR:0x1000^(1<<bit)}) and x[READY]==1
for bit in range(24):
    assert not run({MODE:ENABLE^(1<<bit)},{CURSOR:0x1000})
    x={MODE:ENABLE,READY:1^(1<<bit)}
    assert all(v==0 for _,v in run(x,{CURSOR:0x1000})) and x[READY]==1^(1<<bit)
print(len(code),'DSP words. 512 offsets, bypass, underrun, register restore and guard cases passed')
import tempfile,subprocess
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'bridge'
    subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined',
                    str(Path(__file__).with_name('bridge_test.c')),'-o',exe],check=True)
    payload=subprocess.check_output([exe])
assert len(payload)%192==0
for start in range(0,len(payload),192):
    frame=start//6
    x={MODE:ENABLE,READY:1}
    x.update(mailbox([int.from_bytes(payload[j:j+3],'big') for j in range(start,start+192,3)]))
    writes=run(x,{CURSOR:0x1000+((1000+2*frame)%1024)})
    assert len(writes)==64 and x[READY]==0
    for i,(addr,value) in enumerate(writes):
        left=(frame+i//2)*173&65535
        assert addr==0x1000+((1000+2*frame+i)%1024)
        assert value==(left^(65535 if i%2 else 0))<<8
print(len(payload)//6,'stereo frames: USB packets -> simulated exchange -> DSP instruction model passed')
