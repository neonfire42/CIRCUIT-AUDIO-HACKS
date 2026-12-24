from probe import change, here

def apply(work, *, align_reply=False, mismatch_bytes=False, repair_first_word=False):
    runtime = work/'a16/runtime.c'
    source = (here/'dma_capture.h').read_text()
    if align_reply:
        # The hardware sample matched from the second 24-bit reply.
        # Preserve the full comparison and periodic requalification.
        source = source.replace('const uint8_t *rx=d->rx;', 'const uint8_t *rx=d->rx+3;')
        source = source.replace('i<129;i+=3','i<132;i+=3')
        source = source.replace('d->rx[128]=255;', 'd->rx[131]=255;')
        source = source.replace('iface,d->rx,d->tx,129);','iface,d->rx,d->tx,132);')
    if mismatch_bytes:
        source = source.replace('rx[144];','rx[132];\n volatile uint32_t mismatch[3];')
        source = source.replace('          differences++;','''          if(differences<3){
             d->mismatch[differences]=i|((uint32_t)bytes[i]<<8)|((uint32_t)rx[i]<<16);
          }
          differences++;''')
    if repair_first_word:
        if not align_reply:
            raise ValueError('First-word repair requires the aligned reply')
        source = source.replace('       return late||ticks>period/2?2:1;', """       if(late||ticks>period/2)return 2;
       /* Read the affected word by its explicit address. Keep the
          remaining 126 DMA bytes untouched for qualification. */
       uint32_t first_word;
       if(!spi_read4486(bus->timing,addr,&first_word))return -1;
       d->rx[3]=first_word>>16;
       d->rx[4]=first_word>>8;
       d->rx[5]=first_word;
       return 1;""")
    types, target = source.split('#ifdef TARGET_4486', 1)
    change(runtime, 'typedef struct { volatile uint32_t head_guard;',
           types+'\ntypedef struct { volatile uint32_t head_guard;')
    change(runtime, 'unsigned timing_pad; } State;',
           'unsigned timing_pad; DmaCapture rx_dma; } State;')
    # TX already includes the common register, handle and deselect helpers.
    transfer = target[target.index('static int dma_transfer') : target.index('#undef DMA_REG')]
    if repair_first_word:
        transfer = transfer.replace('void *bus)', 'CaptureSpi *bus)')
    change(runtime, '#include "../a37/tx_dma.h"',
           transfer+'\n#include "../a37/tx_dma.h"')
    for file in (work/'a16/boot_region.h', work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004dc18','0x2004dab8'))
    change(runtime, ' if(!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}', '''
 DmaCapture *d=&s->rx_dma;
 int reference=d->reason||need_reference(d);
 if(reference&&!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
 if(!d->reason){
    int result=decide_dma(d,bytes,reference,dma_transfer(d,f->slot,&bus));
    if(result<0){s->tx.mode=4;t->fault=TIMING_FENCE;t->burst=3;return -1;}
    if(!result&&!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
 }''')
    # Never launch on either path following an unretired transfer.
    change(runtime, ' int reference=d->reason||need_reference(d);',
           ' if(s->tx.mode==4)return -1;\n int reference=d->reason||need_reference(d);')
