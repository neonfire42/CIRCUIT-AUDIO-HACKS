/* Preflight for the normal SPI2 DSP path, not the sample-memory command.
   Snapshot and reserve must run in a single serialized section under
   the stock bus lock. No register writes. Do not release the lock on
   launch until DMA retirement and cache synchronization are confirmed. */
#define A18_LOW_OVERHEAD
#include "../a17/capture_platform.h"
typedef struct {
 uint32_t cr1,cr2,sr,rx_cr,tx_cr;
 unsigned exclusive,clocked,rx_free,tx_free,rx_left,tx_left;
 unsigned suspended,cache_ready,slot_owned,main_dsp;
} Snapshot;
enum GateResult { SKIP,READY_TO_RESERVE };
int can_reserve(const Snapshot *s){
 if(!s||s->exclusive!=1||s->clocked!=1||s->rx_free!=1||s->tx_free!=1||
    s->rx_left||s->tx_left||s->suspended||s->cache_ready!=1||
    s->slot_owned!=1||s->main_dsp!=1)return SKIP;
 return capture_spi_idle(s->cr1,s->cr2,s->sr,s->rx_cr,s->tx_cr)
     &&(s->cr2&3u)==3u?READY_TO_RESERVE:SKIP;
}
/* Non-spinning reservation. Use this with a lower-level launch, never
   the wrapper at 0x080377ac, which would attempt to claim both again. */
static int claim_byte(volatile uint8_t *p){
 uint8_t one=1;
 return __atomic_compare_exchange_n(p,&one,0,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
int reserve_pair(const Snapshot *s,volatile uint8_t *a,volatile uint8_t *b){
 if(!can_reserve(s)||!a||!b||a==b||!claim_byte(a))return 0;
 if(claim_byte(b))return 1;
 __atomic_store_n(a,1,__ATOMIC_RELEASE);
 return 0;
}
#ifdef __ARM_ARCH_7EM__
int reserve_idle_spi2(const Snapshot *s,volatile uint8_t *a,volatile uint8_t *b){
 return can_reserve(s)&&capture_spi2_idle()&&reserve_pair(s,a,b);
}
#endif
