"""Subset decoder from DSP56300 instruction fields, independent of emitter."""
def decode(words,base):
    pc=base;ins={}
    while pc<base+len(words):
        start=pc;w=words[pc-base];pc+=1
        def ext():
            nonlocal pc
            pc+=1
            return words[pc-base-1]
        if w==0x61f400:op=('imm',17,ext())
        elif w in (0x07f091,0x077091):op=('pread' if w&32768 else 'pwrite',17,ext())
        elif w==0x61f000:op=('load',17,ext())
        elif w&0xff7fff==0x057039:op=('load' if w&0x8000 else 'store',57,ext())
        elif w&0xff7fff==0x057021:op=('load' if w&0x8000 else 'store',33,ext())
        elif w==0x05f421:op=('imm',33,ext())
        elif w in (0x545900,0x446100):
            ea=(w>>8)&63
            reg=((w>>17)&24)|((w>>16)&7)
            op=('store_indirect',reg,ea&7,ea>>3==3)
        elif w&0xffffe0==0xad100:op=('clear',17,w&31,ext())
        elif w in (0,12):op=('ret' if w else 'nop',)
        elif w>>22==1 and w&0x2040ff==0x4000:
            reg=((w>>17)&24)|((w>>16)&7)
            ea=(w>>8)&63
            assert reg in (4,12) and ea in (48,52)
            assert ea!=52 or w&32768
            op=('imm' if ea==52 else 'load' if w&32768 else 'store',reg,ext())
        elif (w&0xffc0ff)==0x0ac080 and (w>>8)&63==48:op=('jmp',ext())
        elif (w&0xffc0e0)==0xac020:op=('bit',(w>>8)&63,w&31,ext())
        elif (w&0xffff81)==0xc1e80:op=('shr' if w&64 else 'shl',(w>>1)&31)
        elif w>>8==0x2000 and w&207==66 and (w>>4)&3==0:op=('or',)
        else:raise ValueError(hex(w))
        ins[start]=(op,pc)
    for op,_ in ins.values():
        if op[0] in ('jmp','bit','clear'):assert op[-1] in ins
    return ins

def run(ins,mem,program=None,*,a1=0x987654,sr=0x50a17b,m1=0x3ff):
    assert not sr&(1<<17), 'model supports only 24-bit arithmetic'
    pc=min(ins);r={4:0x121212,12:a1,33:m1,57:sr}
    for _ in range(2000):
        op,pc=ins[pc];k=op[0]
        if k=='ret':
            assert r=={4:0x121212,12:a1,17:0x2e10,33:m1,57:sr}
            return
        if k=='pread':r[17]=program[op[2]]
        if k=='pwrite':program[op[2]]=r[17]
        if k=='load':r[op[1]]=mem[op[2]]
        if k=='store':mem[op[2]]=r[op[1]]
        if k=='store_indirect':
            reg=16+op[2]
            mem[r[reg]]=r[op[1]]
            if op[3]:
                assert r[32+op[2]]&0xffff==0xffff
                r[reg]=(r[reg]+1)&0xffffff
        if k=='imm':r[op[1]]=op[2]
        if k=='bit' and r[op[1]]&(1<<op[2]):pc=op[3]
        if k=='clear' and not r[op[1]]&(1<<op[2]):pc=op[3]
        if k=='jmp':pc=op[1]
        if k in ('shr','shl','or'):
            carry=r[57]&1
            if k=='shr':
                carry=(r[12]>>(op[1]-1))&1
                r[12]>>=op[1]
            if k=='shl':
                carry=(r[12]>>(24-op[1]))&1
                r[12]=(r[12]<<op[1])&0xffffff
            if k=='or':r[12]|=r[4]
            # Model the low flags needed to catch a missing SR restore.
            r[57]=(r[57]&~15)|((r[12]>>23)<<3)|(4 if r[12]==0 else 0)|carry
    raise AssertionError('no return')
