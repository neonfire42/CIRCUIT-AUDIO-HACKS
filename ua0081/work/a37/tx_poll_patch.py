from probe import change,here

def apply(work):
    runtime=work/'a16/runtime.c'
    source=(here/'tx_poll.h').read_text()
    types,functions=source.split('static int tx_poll_due',1)
    change(runtime,'typedef struct { volatile uint32_t head_guard;',types+'typedef struct { volatile uint32_t head_guard;')
    change(runtime,'TxTiming tx_timing; } State;', 'TxTiming tx_timing; TxPoll tx_poll; unsigned timing_pad; } State;')
    change(runtime,'#include "worker_route.h"', 'static int tx_poll_due'+functions+'\n#include "worker_route.h"')
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004dc38','0x2004dc20'))
    change(work/'a16/worker_route.h','s->tx.valid=0;', 's->tx_poll.divisor=0;s->tx.valid=0;')
    change(runtime,'TxPipeline *tx_owner', 'int tx_poll_ready(void *ctx,uint32_t *ready);\nTxPipeline *tx_owner')
    change(runtime,'static int tx_read_ready(State *s,unsigned *ready){','int tx_poll_ready(void *ctx,uint32_t *ready){\n State *s=ctx;')
    stock=work/'a37/stock_stream.c'
    change(stock,'    int ok=s->read24(s->ctx,READY_ADDR,&ready);','''    extern int tx_poll_ready(void *,uint32_t *);
    int result=tx_poll_ready(s->ctx,&ready);
    if(!result)return PB_WAIT;''')
    change(stock,'    if(!ok||ready>1)', '    if(result<0||ready>1)')
    target=work/'a37/playback_target.h'
    change(target,' if(play_service(w,u)==PB_SENT)s->sent_blocks++;',''' if(w->applied!=u->queue.generation||!w->stream.running)s->tx_poll.divisor=0;
 if(play_service(w,u)==PB_SENT){
    s->sent_blocks++;
    s->tx_poll.last_tick=CAPTURE_SYSTICK_VALUE;
    s->tx_poll.last_ms=service_time();
    s->tx_poll.divisor=8;
 }''')
    change(runtime,'t->sum[2],t->peak[2]};','t->sum[2],t->peak[2],s->tx_poll.reads,s->tx_poll.deferred};')
