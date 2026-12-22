"""Exercise indexed DSP packing with synthetic addresses, without an image."""
import hashlib
from pathlib import Path
import sys
from decode import decode,run
from packed import BASE,IDLE,LATCH,MIX,NEXT,OVERRUN,PAYLOAD_WORDS,RUN,TOKEN,generate


class ObservedMemory(dict):
    def __init__(self):
        super().__init__({RUN:0})
        self.writes=[]

    def __setitem__(self,key,value):
        self.writes.append((key,value))
        super().__setitem__(key,value)


def wider_slots():
    # Read-only modelling of two candidate stock windows.
    return tuple(0x3400+i*(PAYLOAD_WORDS+1) for i in range(23))+(0x3d90,)


def check_ring(slots,output=None):
    windows={addr for slot in slots for addr in range(slot,slot+44)}
    flags=tuple(s+PAYLOAD_WORDS for s in slots)
    code=generate(slots)
    ins=decode(code,BASE)
    mem=ObservedMemory()
    program={LATCH:0}
    run(ins,mem,program)
    assert program[LATCH]==1 and not mem.writes
    mem[RUN]=TOKEN
    run(ins,mem,program)
    assert mem[IDLE]==1 and not any(mem[a] for a in flags)
    mem[RUN]=TOKEN+1
    for i in range(1024):
        slot=i%len(slots)
        payload=[((i*64+k)*31337&65535)<<8 | ((k+i)&255) for k in range(64)]
        mem.update({MIX+k:v for k,v in enumerate(payload)})
        mem.writes.clear()
        run(ins,mem,program,m1=(0x3ff^i),a1=i*1597)
        written=[addr for addr,_ in mem.writes if addr in windows]
        assert written==list(range(slots[slot],flags[slot]+1))
        wire=b''.join(mem[slots[slot]+j].to_bytes(3,'big') for j in range(PAYLOAD_WORDS))
        assert wire==b''.join((v>>8).to_bytes(2,'big') for v in payload)+b'\0'
        if output is not None:output.write(wire)
        assert mem[flags[slot]]==1 and mem[NEXT]==(slot+1)%len(slots)
        if i==len(slots)-1:
            mem.writes.clear()
            run(ins,mem,program)
            assert mem[OVERRUN]==1 and mem[NEXT]==0
            assert not any(addr in windows for addr,_ in mem.writes)
            for a in flags:mem[a]=0
        if i>=len(slots):mem[flags[slot]]=0
    print(f'{len(slots)} slots, {len(code)} DSP program words, all PCM16 values and publish/overflow order passed')
    return len(code)


def main():
    a15=generate()
    assert hashlib.sha256(b''.join(w.to_bytes(3,'big') for w in a15)).hexdigest()==(
        'acba52222730d484f39d3933d46b61ec17d7d281fd7293ab5f4df319bcc177f3'
    )
    # Only use these stock windows in the model. The wider layout has not
    # been written to a live DSP or added to the firmware linker.
    stock=Path(__file__).resolve().parent.parent/'probe'/'base.bin'
    assert hashlib.sha256(stock.read_bytes()).hexdigest()==(
        'b897e0f01c403974eafae32074876234f2da7ef834796a485993acf01423f8da'
    )
    stride=PAYLOAD_WORDS+1
    slots=wider_slots()
    assert all(0x3400<=a and a+stride<=0x3800 for a in slots[:-1])
    assert 0x3d90<=slots[-1] and slots[-1]+stride<=0x3dd0
    if len(sys.argv)>1:
        with open(sys.argv[1],'wb') as output:check_ring(slots,output)
    else:
        check_ring(slots)
    print(f'{len(slots)*stride} data words needed, including flags; stock A15 emitter bytes preserved')
    for invalid in ((0x6000,0x6020),(0x3d8c,),(0x3d60,),()):
        try:
            generate(invalid)
        except ValueError:
            continue
        raise AssertionError('invalid buffer layout accepted')


if __name__=='__main__':
    main()
