"""Build the candidate input monitor in a disposable copy of the capture project."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil,subprocess,sys
import trace as fingerprints
here=Path(__file__).resolve().parent
def change(file,a,b):
    s=file.read_text()
    assert s.count(a)==1,a
    file.write_text(s.replace(a,b))
def patch(w):
    p=w/'a16/packed.py'
    # Read only from Y. Preserve R2 and M2. Five scratch words in the
    # indexed-slot build's unused gap, outside all payloads and flags.
    change(p,'        pack(lambda _k:emit(0x545900))', '''        emit(0x627000,0x3d83,0x057022,0x3d84)
        emit(0x05f422,0x3ff,0x6af000,0xffd,0,0)
        for i in range(21):
            for addr in (0x3d8d,0x3d8e,0x3d8f):
                emit(0x5cda00)
                write_a1(addr)
            read_a1(0x3d8e);right(16);write_a1(TEMP)
            read_a1(0x3d8d);right(8);left(8);merge(lambda _:emit(0x545900),0)
            read_a1(0x3d8f);right(8);write_a1(TEMP)
            read_a1(0x3d8e);right(8);left(16);merge(lambda _:emit(0x545900),0)
        emit(0x5cda00);right(8);left(8);emit(0x545900)
        emit(0x62f000,0x3d83,0x05f022,0x3d84,0,0)
        #''')
    d=w/'a16/decode.py'
    change(d,'        if w==0x61f400:', '''        if w==0x627000:op=('store',18,ext())
        elif w==0x62f000:op=('load',18,ext())
        elif w==0x057022:op=('store',34,ext())
        elif w==0x05f022:op=('load',34,ext())
        elif w==0x05f422:op=('imm',34,ext())
        elif w==0x6af000:op=('yload',18,ext())
        elif w==0x5cda00:op=('ynext',)
        elif w==0x61f400:''')
    change(d,'m1=0x3ff):','m1=0x3ff,y=None):')
    change(d,'r={4:','r={18:0x1234,34:0x7f,4:')
    change(d,'assert r=={4:','assert r=={18:0x1234,34:0x7f,4:')
    change(d,"        if k=='pread':",'''        if k=='yload':r[op[1]]=y[op[2]]
        if k=='ynext':
            assert r[34]==1023 and 0x1000<=r[18]<0x1400
            r[12]=y[r[18]]
            r[18]=0x1000+((r[18]+1)&1023)
        if k=='pread':''')
    for f in ('build.py','verify_target.py'):
        file=w/'a17'/f
        file.write_text(file.read_text().replace('0x40+int(str(revision),16)','0x79').replace("f'UA{revision:04d}'","'UA0039'"))
def check(w):
    sys.path[:0]=[str(w/'a16'),str(w/'a17')]
    import packed as p
    from decode import decode,run
    from replay import SLOTS
    code=p.generate(SLOTS)
    ins=decode(code,p.BASE)
    x={p.RUN:0};pr={p.LATCH:0}
    run(ins,x,pr);x[p.RUN]=p.TOKEN;run(ins,x,pr)
    x[p.RUN]=p.TOKEN|1
    for i in range(512):
        start=2*i
        y={0xffd:0x1000+start}
        samples=[((i*751+k*564731)^0x80ff53)&0xffffff for k in range(64)]
        y.update({0x1000+((start+k)%1024):v for k,v in enumerate(samples)})
        slot=SLOTS[i%len(SLOTS)]
        run(ins,x,pr,y=y)
        assert x[slot+43]==1
        data=b''.join(x[slot+j].to_bytes(3,'big') for j in range(43))
        assert data==b''.join((s>>8).to_bytes(2,'big') for s in samples)+bytes(1)
        x[slot+43]=0
    print('Monitor model:',len(code),'DSP words, 512 stereo blocks passed')
if __name__=='__main__':
    with TemporaryDirectory() as tmp:
        base=Path(tmp);w=base/'work'
        for folder in ('a16','a17','observe','live/clock','probe'):
            shutil.copytree(here.parent/folder,w/folder,ignore=shutil.ignore_patterns('__pycache__'))
        shutil.copytree(here.parent.parent/"github-v1/usb-audio/template",base/"outputs/Tracks4486-Audio-A16")
        patch(w);check(w)
        subprocess.run([sys.executable,'-B',str(w/'a17/build.py'),'--direct36'],cwd=base,check=True)

        from package_monitor import package
        package(base/'outputs/Tracks4486-Audio-A36')
