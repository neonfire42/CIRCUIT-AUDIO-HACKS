"""Compare one-block checkpoints with one conditional retry. Synthetic schedule."""
from replay import BUFFERS,Turn,simulate
for delay in (180,210,230,250,300):
    turns=[Turn(delay,2)]*240+[Turn(10000,2)]
    def run(retry):
        return simulate(turns,429,seconds=10,buffers=BUFFERS,second_below=retry)
    old,new=run(0),run(BUFFERS.high_watermark-16)
    print(delay,old.dropped_blocks,new.dropped_blocks,new.inserted_frames,new.maximum_slots)
    assert not new.dropped_blocks and not new.inserted_frames
