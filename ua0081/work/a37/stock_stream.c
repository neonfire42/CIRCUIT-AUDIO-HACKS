/* Target candidate, no hardware binding. Caller holds the stock semaphore
   for each transaction. Requires the 26-slot capture layout on both CPUs.
   write24 must perform the stock address/data GPIO cycles, check each
   exchange and report completion. The unchecked stock void call is unsafe. */
#include "playback.c"
enum { PCM_BASE=0x3d90+3*44, MODE_ADDR=PCM_BASE+43, READY_ADDR=MODE_ADDR+1,
       PLAY_ENABLE=0x506c79 };
typedef struct {
    void *ctx;
    int (*read24)(void *,unsigned,uint32_t *);
    int (*write24)(void *,unsigned,uint32_t);
    volatile uint16_t *cache;
    unsigned running,failed;
} StockStream;
enum ResultPB { PB_ERROR=-1, PB_WAIT=0, PB_SENT=1, PB_SILENT=2 };
static int fault_pb(StockStream *s){
    *s->cache=UINT16_MAX;s->failed=1;return PB_ERROR;
}
static int flag_pb(StockStream *s,unsigned addr,unsigned value){
    uint32_t readback;
    *s->cache=UINT16_MAX;
    int ok=s->write24(s->ctx,addr,value)&&s->read24(s->ctx,addr,&readback)
           &&readback==value;
    *s->cache=UINT16_MAX;
    return ok;
}
/* Only at a quiescent stream boundary. Disable before discarding any
   previous ready flag. A failed bus needs external reset/reconciliation. */
int switch_mailbox(StockStream *s,unsigned on){
    if(s->failed)return PB_ERROR;
    s->running=0;

    if(!flag_pb(s,MODE_ADDR,0)||!flag_pb(s,READY_ADDR,0))return fault_pb(s);
    if(on){
        if(!flag_pb(s,MODE_ADDR,PLAY_ENABLE))return fault_pb(s);

        s->running=1;
    }
    return 1;
}
int switch_pb(StockStream *s,Playback *p,unsigned on){
    playback_alt(p,0);
    if(switch_mailbox(s,on)==PB_ERROR)return PB_ERROR;
    if(on)playback_alt(p,1);
    return 1;
}
int pump_pb(StockStream *s,Playback *p){
    if(s->failed)return PB_ERROR;
    if(!s->running||!p->active)return PB_WAIT;
    /* No SPI poll during digital silence or startup buffering. */
    if(!PB_LOAD(p->primed)&&PB_LOAD(p->gap)==p->observed&&
       PB_LOAD(p->head)-p->tail<PB_PRIME)return PB_SILENT;
    uint32_t ready;
    int ok=s->read24(s->ctx,READY_ADDR,&ready);
    *s->cache=UINT16_MAX;
    if(!ok||ready>1)return fault_pb(s);
    if(ready)return PB_WAIT;
    uint8_t block[64][3];
    if(playback_pull(p,block)!=PB_DATA)return PB_SILENT;
    /* Match capture packing: 128 big-endian PCM bytes and a zero pad.
       Only the PCM bytes are used, never the prototype command byte. */
    uint32_t word=0;
    for(unsigned i=0;i<129;i++){
        unsigned byte=i==128?0:block[i/2][1+i%2];
        word=(word<<8)|byte;
        if(i%3==2){
            if(!s->write24(s->ctx,PCM_BASE+i/3,word))return fault_pb(s);
            word=0;
        }
    }
    /* Only publish after all 64 completions. The consumer can clear READY
       immediately, so reading it back here would be racy. */
    int sent=s->write24(s->ctx,READY_ADDR,1);
    *s->cache=UINT16_MAX;
    return sent?PB_SENT:fault_pb(s);
}
