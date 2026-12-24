"""Check build 4486's two distinct SPI paths and offline tests."""
import struct,subprocess,tempfile
from pathlib import Path
from trace import match
here=Path(__file__).resolve().parent
stock=(here.parent/'probe/base.bin').read_bytes()
def word(i):return struct.unpack_from('<I',stock,i-0x10000)[0]
def call(i,target):
    a,c=struct.unpack_from('<HH',stock,i-0x10000)
    assert a&0xf800==0xf000 and c&0xd000==0xd000
    s=a>>10&1
    delta=(s<<24)|((1^s^(c>>13&1))<<23)|((1^s^(c>>11&1))<<22)|((a&1023)<<12)|((c&2047)<<1)
    assert i+4+delta-(s<<25)==target
assert word(0x3bae4)==word(0x29670)==0x20000314
assert word(0x1c37c)==0x40026400 and word(0x1c380)==0x40026000
for pair in [(0x39644,0x48d68),(0x48d98,0x29528),(0x29594,0x3b9de),
             (0x3ba14,0x377ac),(0x3ba3c,0x37808),(0x3ba48,0x23414),
             (0x377b6,0x24808),(0x377bc,0x24808),(0x377c8,0x1c072),
             (0x37824,0x1c072),(0x29504,0x3baa2),(0x2950e,0x3baa2),
             (0x3bac6,0x37960)]:call(*pair)
match(0x1a0,'449100 609000 0ac42f 0001a9 44d800 447000 ffff93')
match(0x263,'6ff000 000ffd 05f427 0003ff 60f400 002e10')
print('Stock 4486 bulk DMA and polled DSP paths verified separately',flush=True)
with tempfile.TemporaryDirectory() as tmp:
 for name,test in [('dma_probe','dma_test'),('dma_shadow','dma_shadow_test'),('dma_gate','dma_gate_test'),('dma_adapter','dma_adapter_test')]:
    common=['clang','-Wall','-Wextra','-Werror','-O2']
    exe=Path(tmp)/name
    subprocess.run(common+['-target','arm-none-eabi','-mcpu=cortex-m7','-mthumb','-ffreestanding','-c',str(here/(name+'.c')),'-o',str(exe)+'.o'],check=True)
    subprocess.run(common+['-fsanitize=undefined',str(here/(test+'.c')),'-o',exe],check=True)
    subprocess.run([exe],check=True)
