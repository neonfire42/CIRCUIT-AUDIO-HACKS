"""Feed actual ARM-side packing logic into the DSP instruction model."""
from mixer_test import run,MODE,READY,ENABLE,PCM,CURSOR,Path,tempfile,subprocess
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'stock'
    subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined',
                    str(Path(__file__).with_name('stock_test.c')),'-o',exe],check=True)
    subprocess.run([exe],check=True)
    payload=subprocess.check_output([exe,'emit'])
assert len(payload)==1493*129
for idx in range(len(payload)//129):
    data=payload[idx*129:(idx+1)*129]
    assert not data[-1]
    x={MODE:ENABLE,READY:1}
    x.update({PCM+i//3:int.from_bytes(data[i:i+3],'big') for i in range(0,129,3)})
    offset=(idx*64+1000)%1024
    output=run(x,{CURSOR:0x1000+offset})
    assert len(output)==64 and not x[READY]
    for i,(addr,value) in enumerate(output):
        left=((idx*32+i//2)*173)&65535
        assert addr==0x1000+(offset+i)%1024
        assert value==(left^(65535 if i%2 else 0))<<8
print(len(payload)//129*32,'stereo frames through stock mailbox model and DSP unpacker')
