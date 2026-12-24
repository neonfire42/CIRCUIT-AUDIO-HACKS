from probe import change,here
def apply(w):
    a=w/'a16';b=w/'a17';c=w/'a37'
    for f in (a/'boot_region.h',b/'verify_target.py'):
        f.write_text(f.read_text().replace('0x2004dd80','0x2004dc58'))
    change(c/'stock_stream.c','#include "playback.c"','#include "playback.c"\n#include "tx_pipeline.h"')
    change(c/'stock_stream.c','static int pb_payload(', 'static int tx_payload(')
    change(c/'stock_stream.c','int fast=pb_payload','int fast=tx_payload')
    change(c/'stock_stream.c','int pulled=playback_pull(p,block);','extern TxPipeline *tx_owner(void *);\n    int pulled=tx_take(tx_owner(s->ctx),p,block);')
    change(a/'runtime.c','burst_blocks; } State;', 'burst_blocks; TxPipeline tx; } State;\nTxPipeline *tx_owner(void *ctx){return &((State*)ctx)->tx;}')
    h=(c/'dma_capture.h').read_text()
    shared=h[h.index('#define DMA_REG'):h.index('static int dma_transfer')]
    change(a/'runtime.c','#include "../a37/burst_write.h"', '#include "../a37/burst_write.h"\n'+shared+'\n#include "../a37/tx_dma.h"\n#undef DMA_REG')
    change(a/'worker_route.h','s->burst_state=0;', 's->tx.valid=0;if(s->tx.mode!=4)s->tx.mode=0;s->burst_state=0;')
    change(c/'playback_target.h','if(w->stream.failed||','if(s->tx.mode==4||w->stream.failed||')
