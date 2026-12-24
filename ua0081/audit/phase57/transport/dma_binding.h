#pragma once
#include "duplex_transaction.h"
#include "paired_dma.h"
/* Permanent storage supplied by caller. No stack DMA buffers.
 * Control exchange and ACK remain separate from the payload driver.
 * phase_ready must establish the data phase independently for each burst.
 */
typedef struct {
 DuplexBus bus;
 DxDma *dma;
 void *control;
 int (*read)(void *,unsigned,uint32_t *);
 int (*write)(void *,unsigned,uint32_t);
 int (*word)(void *,const uint8_t *,uint8_t *);
 int (*ack)(void *,uint32_t *);
 int (*phase_ready)(void *);
} DxBinding;
static int dx_bound_read(void *p,unsigned a,uint32_t *v){DxBinding *b=p;return b->read(b->control,a,v);}
static int dx_bound_write(void *p,unsigned a,uint32_t v){DxBinding *b=p;return b->write(b->control,a,v);}
static int dx_bound_ack(void *p,uint32_t *v){DxBinding *b=p;return b->ack(b->control,v);}
static int dx_bound_exchange(void *p,const uint8_t *t,uint8_t *r,size_t n){
 DxBinding *b=p;
 if(b->dma->quarantined)return 0;
 if(n==3)return b->word(b->control,t,r);
 if(n!=DX_BYTES||!b->phase_ready(b->control))return 0;
 return dx_dma_payload(b->dma,t,r,n);
}
/* Bind once at boot, never rebind to clear quarantine. Caller must verify
 * DMA accessibility and lifetime of storage, and hold task lock on run. */
static int dx_bind(DxBinding *b,volatile uint16_t *cache){
 if(!b||!cache||!b->dma||((uintptr_t)b->dma&31)||b->dma->quarantined||b->bus.quarantined||!b->read||!b->write||!b->word||!b->ack||!b->phase_ready)return 0;
 b->bus=(DuplexBus){.ctx=b,.read=dx_bound_read,.write=dx_bound_write,.exchange=dx_bound_exchange,.cache=cache,.finish_ack=dx_bound_ack};
 return 1;
}
static int dx_run(DxBinding *b,unsigned slot,const uint8_t *tx,uint8_t *rx){
 if(!b||b->bus.ctx!=b||!tx||!rx)return 0;
 if(b->dma->quarantined){b->bus.quarantined=1;return -1;}
 int result=dx_transaction(&b->bus,slot,tx,rx);
 if(result<0)b->dma->quarantined=1;
 return result;
}
