"""Synthetic timing stress. Half costs are assumptions, not device measurements."""
def replay(delay,split,first=165,second=195):
    cool=slots=frames=drops=pads=peak=turn=parts=0
    source=usb=now=0
    primed=partial=False
    def advance(end):
        nonlocal source,usb,slots,frames,primed,drops,pads,peak
        while min(source,usb)<=end:
            if source<=usb:
                if slots==28:drops+=1
                else:slots+=1
                peak=max(peak,slots)
                source+=2000
            else:
                primed |= frames>=1088
                if primed:
                    n=48+(frames>1120)-(frames<1056)
                    if frames<n:pads+=48-frames
                    frames=max(0,frames-n)
                usb+=3000
    while now<30000000:
        turn+=1
        now+=3*(17000 if turn%800==0 else delay)
        advance(now)
        if not slots or frames>1120:continue
        start=not cool and split and not partial and frames>=1056
        now+=3*(first if start else second if partial else 326)
        advance(now)
        if start:partial=True;continue
        cool=64 if partial and (turn%800==0 or delay>140) else max(0,cool-1)
        parts+=partial
        partial=False
        slots-=1;frames+=32
    return drops,pads,peak,parts
if __name__=='__main__':
    for delay in (75,125,175,225,275):
        result=replay(delay,True)
        print(delay,replay(delay,False),result)
        assert result[:2]==(0,0) and result[3]>0
