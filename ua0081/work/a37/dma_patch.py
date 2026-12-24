from probe import change,here
def apply(w):
    r=w/'a16/runtime.c'
    change(r,'typedef struct { volatile uint32_t head_guard;', (here/'dma_capture.h').read_text()+'\ntypedef struct { volatile uint32_t head_guard;')
    change(r,'saved_mask; } State;', 'saved_mask; DmaCapture dma; } State;\n_Static_assert(__builtin_offsetof(State,dma)%32==0,"unaligned DMA buffer");')
    for f in (w/'a16/boot_region.h',w/'a17/verify_target.py'):
        f.write_text(f.read_text().replace('0x2004e700','0x2004e5a0'))
    change(r,' if(!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}', ''' DmaCapture *d=&s->dma;
 int reference=d->reason||need_reference(d);
 if(reference&&!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
 if(!d->reason){
    int result=decide_dma(d,bytes,reference,dma_transfer(d,f->slot,&bus));
    if(result<0){t->fault=TIMING_FENCE;t->burst=3;return -1;}
    if(!result&&!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
 }''')
