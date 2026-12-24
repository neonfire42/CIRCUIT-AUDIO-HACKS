/* Read-only probe planner. Host or compile only. A real driver must
   hold the bus until the stock callback and both DMA streams retire.
   Only test block-aligned reads following a validated cursor sample.
   No physical addresses are dereferenced or DMA streams started here. */
#include <stdint.h>
enum { D_WORDS=64,D_BYTES=195,D_FIRST=0x1000,D_LIMIT=0x1400 };
typedef struct {
    _Alignas(32) uint8_t tx[224];
    _Alignas(32) uint8_t rx[224];
    uint32_t generation,start_us,addr,busy;
} Probe;
_Static_assert(sizeof(Probe)==480,"DMA scratch size");
uint32_t plan_read(Probe *d,uint32_t cursor,uint32_t us){
    if(d->busy||cursor<D_FIRST||cursor>=D_LIMIT||(cursor&63))return 0;
    /* Candidate X block preceding the next mix cursor. */
    d->addr=cursor==D_FIRST?D_LIMIT-D_WORDS:cursor-D_WORDS;
    d->tx[0]=0x80;d->tx[1]=d->addr>>8;d->tx[2]=d->addr;
    for(unsigned i=3;i<D_BYTES;i+=3){
        d->tx[i]=0x40;d->tx[i+1]=0;d->tx[i+2]=0;
    }
    if(!++d->generation)++d->generation;
    d->start_us=us;d->busy=1;
    return d->generation;
}
/* Caller supplies monotonic microseconds and separately validated
   ownership and cache fences. A timeout cannot free an active buffer. */
int finish_read(Probe *d,uint32_t id,uint32_t us,unsigned bytes,
                int fenced,int error,int16_t pcm[64]){
    if(!d->busy||id!=d->generation||!fenced)return 0;
    d->busy=0;
    if(error||bytes!=D_BYTES||us-d->start_us>=667)return -1;
    for(unsigned i=0;i<64;i++)
        pcm[i]=(int16_t)((unsigned)d->rx[3+i*3]<<8|d->rx[4+i*3]);
    return 1;
}
