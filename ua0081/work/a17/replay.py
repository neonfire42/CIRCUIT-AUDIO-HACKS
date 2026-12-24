"""Replay 48 kHz PCM with the expanded ring and inter-task checkpoints."""
from io import BytesIO
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import subprocess
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'a16'))
from gap_model import Buffers, Turn, USB_FRAME, simulate
from wide_ring_test import check_ring

BUFFERS=Buffers(28,1152,1088,1056,1120)
STRIDE=44
SLOTS=tuple(0x3400+i*STRIDE for i in range(23))+tuple(0x3d90+i*STRIDE for i in range(5))


def main():
    assert len(SLOTS)==BUFFERS.dsp_slots
    assert all(s+STRIDE<=0x3800 or 0x3d90<=s<s+STRIDE<=0x3e90 for s in SLOTS)
    pcm=BytesIO()
    check_ring(SLOTS,pcm)
    regular=[Turn(delay) for delay in (250,500,250,400)]*200
    # A schedule that has 18 ms of work split between interruptible tasks,
    # and a schedule where that work is one indivisible stock call.
    split=[Turn(300,1)]*60+[Turn(2000)]
    cases=[
        ('split gap, 475 µs reads',split,475,True),
        ('split gap, 500 µs reads',split,500,False),
        ('16 ms stall, 400 µs reads',[Turn(16000)],400,True),
        ('20 ms stall, 400 µs reads',[Turn(20000)],400,False),
    ]
    source=Path(__file__).resolve().parents[1]/'a16'/'wide_replay.c'
    with TemporaryDirectory() as tmp:
        runner=Path(tmp)/'replay'
        subprocess.run(['clang','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined',
                        '-DA17_DSP_CAPTURE_REPLAY',str(source),'-o',str(runner)],check=True)
        for name,tail,read,clean in cases:
            turns=regular+tail
            schedule=b''.join(struct.pack('<III',3*t.delay_us,t.block_limit,t.lock_busy) for t in turns)
            results=[]
            for phase in range(0,USB_FRAME,375):
                header=struct.pack('<IIII',len(turns),3*read,phase,clean)
                out=subprocess.check_output([str(runner)],input=pcm.getvalue()+header+schedule)
                drops,pads,mismatches,_,peak,busy=map(int,out.split())
                reference=simulate(turns,read,seconds=60,usb_phase=phase,buffers=BUFFERS)
                assert (drops,pads,peak,busy)==(reference.dropped_blocks,reference.inserted_frames,
                                               reference.maximum_slots,reference.skipped_busy)
                assert not clean or not mismatches
                results.append((drops,pads,peak))
            drops,pads,peak=map(max,zip(*results))
            assert clean==(not drops and not pads)
            print(f'{name}: {drops} drops, {pads} pads, peak {peak} DSP slots',flush=True)


if __name__=='__main__':
    main()
