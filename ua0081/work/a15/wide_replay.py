"""Compare timed host PCM replay with the independent queue model."""
from io import BytesIO
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import subprocess

from gap_model import USB_FRAME,WIDER,scenarios,simulate
from wide_ring_test import check_ring,wider_slots


def main():
    payload=BytesIO()
    check_ring(wider_slots(),payload)
    source=Path(__file__).with_suffix('.c')
    with TemporaryDirectory() as scratch:
        runner=Path(scratch)/'wide_replay'
        subprocess.run(['clang','-O1','-Wall','-Wextra','-Werror',
                        '-fsanitize=address,undefined',str(source),'-o',str(runner)],check=True)
        for name,turns,read,buffers,continuous in scenarios():
            if buffers!=WIDER:
                continue
            schedule=b''.join(struct.pack('<III',3*t.delay_us,t.block_limit,t.lock_busy) for t in turns)
            totals=[]
            for phase in range(0,USB_FRAME,375):
                header=struct.pack('<IIII',len(turns),3*read,phase,continuous)
                stdout=subprocess.check_output([str(runner)],input=payload.getvalue()+header+schedule)
                drops,pads,mismatches,samples,peak,busy=map(int,stdout.split())
                reference=simulate(turns,read,seconds=60,usb_phase=phase,buffers=buffers)
                assert (drops,pads,peak,busy)==(reference.dropped_blocks,reference.inserted_frames,
                                               reference.maximum_slots,reference.skipped_busy)
                totals.append((drops,pads,mismatches,samples))
            drops,pads,mismatches,samples=map(max,zip(*totals))
            print(f'{name}: {samples:,} PCM samples, {drops:,} drops, {pads:,} pads, {mismatches:,} mismatches')


if __name__=='__main__':
    main()
