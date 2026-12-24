"""Host-only test. No MIDI, hardware or firmware output."""
from replay import SLOTS, check_ring, BytesIO, TemporaryDirectory, Path, subprocess
here=Path(__file__).resolve().parent
stock=(here.parent/'probe/base.bin').read_bytes()
def words(addr,count):
    start=0x1f6+3*addr
    return [int.from_bytes(stock[i:i+3],'big') for i in range(start,start+3*count,3)]
# Pin the suspected post-increment and cursor store in the stock ISR.
assert words(0x1a4,3)==[0x44d800,0x447000,0xffff93]
assert words(0x1ac,1)==[0x601000]
pcm=BytesIO()
check_ring(SLOTS,pcm)
with TemporaryDirectory() as tmp:
    exe=Path(tmp)/'burst'
    subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined',
                    str(here/'burst_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],input=pcm.getvalue(),check=True)
