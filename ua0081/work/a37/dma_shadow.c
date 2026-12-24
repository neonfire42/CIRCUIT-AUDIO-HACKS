/* Diagnostic only. A published capture slot must remain unacknowledged
   under exclusive bus ownership until retirement. No USB publication.
   Serialized task calls. Driver owns cache maintenance and chip select. */
#include <stdint.h>
enum { SHADOW_BYTES=132, SHADOW_WAIT=0, SHADOW_MATCH=1, SHADOW_SKIP=2,
       SHADOW_BAD=-1,SHADOW_TIMEOUT=-2,SHADOW_FAULT=-3 };
typedef struct {
 _Alignas(32) uint8_t tx[160],rx[160],ref[160];
 uint32_t serial,start,epoch,slot,live,late,failed;
} Shadow;
typedef struct {
 void *ctx;
 /* launch: 1 started, 0 declined without touching hardware, -1 uncertain */
 int (*launch)(void *,const uint8_t*,uint8_t*,unsigned,uint32_t);
 /* poll: 0 pending; 1 fully retired; -1 retired with error. Never return
    nonzero before both DMA streams, SPI and chip select have retired. */
 int (*poll)(void *,uint32_t,unsigned *);
 void (*cancel)(void *,uint32_t);
} DmaOps;
static unsigned capture_base(unsigned slot){
 return slot<23?0x3400+44*slot:0x3d90+44*(slot-23);
}
int shadow_start(Shadow *s,const DmaOps *d,uint32_t now,uint32_t epoch,
                 unsigned slot,const uint8_t *reference){
 if(s->live||s->failed||slot>=26||!reference||reference[128])return SHADOW_FAULT;
 unsigned changes=0;
 for(unsigned i=2;i<128;i+=2)
    changes+=reference[i]!=reference[i-2]||reference[i+1]!=reference[i-1];
 if(changes<16)return SHADOW_SKIP;
 unsigned addr=capture_base(slot);
 s->tx[0]=0x80;s->tx[1]=addr>>8;s->tx[2]=addr;
 for(unsigned i=0;i<129;i++){
    s->ref[i]=reference[i];
    s->rx[i+3]=reference[i]^255;
    s->tx[i+3]=i%3?0:0x40;
 }
 if(!++s->serial)++s->serial;
 s->start=now;s->epoch=epoch;s->slot=slot;s->live=1;s->late=0;
 int rc=d->launch(d->ctx,s->tx,s->rx,SHADOW_BYTES,s->serial);
 if(!rc){s->live=0;return SHADOW_SKIP;}
 if(rc<0){s->failed=1;d->cancel(d->ctx,s->serial);}
 return SHADOW_WAIT;
}
int shadow_poll(Shadow *s,const DmaOps *d,uint32_t now,uint32_t epoch,unsigned slot){
 if(!s->live)return SHADOW_FAULT;
 unsigned n=0;
 int state=d->poll(d->ctx,s->serial,&n);
 if(!s->late&&!s->failed&&(now-s->start>=667||epoch!=s->epoch||slot!=s->slot)){
    s->late=1;
    if(!state)d->cancel(d->ctx,s->serial);
 }
 if(!state)return SHADOW_WAIT;
 s->live=0;
 if(s->late){s->failed=1;return SHADOW_TIMEOUT;}
 if(s->failed||state<0||n!=SHADOW_BYTES){s->failed=1;return SHADOW_FAULT;}
 for(unsigned i=0;i<129;i++)if(s->rx[i+3]!=s->ref[i]){
    s->failed=1;return SHADOW_BAD;
 }
 return SHADOW_MATCH;
}
