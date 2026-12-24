/* Compile-only 4486 adapter. No boot hook. Stock completion interrupts
   must own the two semaphore releases. Caller retains the DSP lock. */
#include "dma_gate.c"
#include "dma_shadow.c"
typedef struct {
 volatile uint32_t cr,remaining,peripheral,memory,other,fifo;
} Stream;
typedef struct {
 Stream *rx,*tx;
 volatile uint8_t *first,*second;
 volatile uint32_t *sr;
 volatile uint16_t *cache;
 void *context;
 int (*preflight)(void*,Snapshot*);
 void (*select)(void*,int);
 void (*sync)(void*,const uint8_t*,uint8_t*,unsigned,int);
 void (*start)(void*,unsigned,void*,unsigned);
 unsigned (*errors)(void*);
 unsigned id,active,bad,n;
 const uint8_t *src;
 uint8_t *dst;
} Transport;
static int compatible(Stream *s,unsigned transmit){
 /* Normal byte transfers, channel 0, single buffer, no circular mode. */
 const uint32_t mask=(7u<<25)|(3u<<18)|(3u<<13)|(3u<<11)|(1u<<9)|
                     (1u<<8)|(3u<<6)|(1u<<5)|1u;
 return (s->cr&(3u<<16))==(1u<<16)&&s->peripheral==0x4000380cu&&!(s->cr&(mask&~(3u<<6)))&&
        ((s->cr>>6)&3)==transmit&&!s->remaining;
}
static int launch_4486(void *ctx,const uint8_t *src,uint8_t *dst,unsigned n,uint32_t id){
 Transport *t=ctx;
 Snapshot s={0};
 if(t->active||!id||n!=SHADOW_BYTES||!src||!dst||
    (((uintptr_t)src|(uintptr_t)dst)&31)||!t->preflight(t->context,&s)||
    !compatible(t->rx,0)||!compatible(t->tx,1)||t->errors(t->context)||
    !reserve_pair(&s,t->first,t->second))return 0;
 t->active=1;t->id=id;t->src=src;t->dst=dst;t->n=n;t->bad=0;
 t->sync(t->context,src,dst,n,0);
 *t->cache=UINT16_MAX;
 t->select(t->context,1);
 /* RX must be armed before the first TX byte can clock the DSP. */
 t->start(t->context,0,dst,n);
 t->start(t->context,1,(void*)src,n);
 return 1;
}
static int poll_4486(void *ctx,uint32_t id,unsigned *n){
 Transport *t=ctx;
 if(!t->active||id!=t->id)return 0;
 t->bad|=t->errors(t->context);
 if((t->rx->cr|t->tx->cr)&1u||*t->first!=1||*t->second!=1)return 0;
 uint32_t sr=*t->sr;
 if(sr&(128u|0x1800u))return 0;
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 t->bad|=sr&(1u|0x600u|0x160u);
 t->bad|=t->rx->remaining|t->tx->remaining;
 t->select(t->context,0);
 t->sync(t->context,t->src,t->dst,t->n,1);
 *t->cache=UINT16_MAX;
 *n=t->bad?0:t->n;t->active=0;
 return t->bad?-1:1;
}
static void cancel_4486(void *ctx,uint32_t id){
 Transport *t=ctx;
 /* Quarantine until real retirement. Never force a stock DMA reset. */
 if(t->active&&t->id==id)t->bad=1;
}
void bind_shadow(DmaOps *d,Transport *t){
 *d=(DmaOps){t,launch_4486,poll_4486,cancel_4486};
}
#ifdef __ARM_ARCH_7EM__
/* Same transfer primitive used at 0x080377c8 and 0x080377da.
   Only bind after verifying the live handles and IRQ completion path. */
void stock_start_4486(void *iface,unsigned tx,void *buffer,unsigned n){
 void *handle=((void *volatile *)iface)[3+tx];
 ((unsigned(*)(void*,void*,unsigned,unsigned))0x0801c073u)(handle,buffer,n,0);
}
#endif
