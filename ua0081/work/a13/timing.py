"""Synthetic saturated capture. Times in thirds of a nanosecond.
Four slots, at most two blocks per service pass. Stop on first overrun.
Assume USB always has queue space. Gap includes all other main-loop work.
"""
from packed import SLOT
from collections import deque
PERIOD=2_000_000
def simulate(hz,extra_ns,gap_us,blocks=90000):
    op=(48*3_000_000_000+hz-1)//hz+3*extra_ns
    # Two flag reads, 43 payload reads and one ACK per block.
    now=produced=consumed=peak=0
    queue=deque()
    def advance(duration):
        nonlocal now,produced,peak
        now+=duration
        while produced<blocks and produced*PERIOD<=now:
            if len(queue)>=len(SLOT):return False
            queue.append(produced*PERIOD)
            produced+=1
            peak=max(peak,len(queue))
        return True
    while consumed<blocks:
        if not advance(gap_us*3000):break
        for _ in range(2):
            if not advance(op):return consumed,peak
            if not queue:break
            if not advance(45*op):return consumed,peak
            queue.popleft()
            consumed+=1
            if consumed==blocks:break
    return consumed,peak
if __name__=='__main__':
    assert len(SLOT)==4
    for hz in (3750000,15000000):
        for gap in (50,250,500,1000):
            count,peak=simulate(hz,2000,gap)
            print(hz,gap,'us gap',count,'blocks before stop or 90000 limit, peak',peak)
