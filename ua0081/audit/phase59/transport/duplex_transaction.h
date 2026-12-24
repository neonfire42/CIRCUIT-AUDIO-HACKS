/* Offline ARM transaction adapter. No hardware binding; not flashable.
 * Caller owns DSP lock and a stable, ready capture slot throughout.
 * All callbacks return 1 only on confirmed completion, otherwise 0.
 * exchange must retire DMA and verify exact byte count before success.
 */
#include <stdint.h>
#include <stddef.h>
enum { DX_BYTES=129, DX_GATE=0x3e4a, DX_SLOT=0x3e4b,
 DX_STATUS=0x3e49, DX_READY=0x3e40, DX_MODE=0x3e3f,
 DX_ARM=0x445501, DX_FINISH=0x445505 };
typedef struct {
 void *ctx;
 int (*read)(void *,unsigned,uint32_t *);
 int (*write)(void *,unsigned,uint32_t);
 int (*exchange)(void *,const uint8_t *,uint8_t *,size_t);
 volatile uint16_t *cache;
 unsigned quarantined;
 /* Must independently establish stock command phase and receive staged ACK.
  * No implementation yet: ordinary exchange is not sufficient. */
 int (*finish_ack)(void *,uint32_t *);
} DuplexBus;
static inline int dx_slot_valid(unsigned a){
 return (a>=0x3400 && a<=0x3400+22*44 && (a-0x3400)%44==0)
 || (a>=0x3d90 && a<=0x3d90+2*44 && (a-0x3d90)%44==0);
}
/* Returns 1: payload received and playback published; 0: refused before
 * activation; -1: quarantine, retain lock until external recovery.
 * Capture retirement remains caller responsibility, after success only.
 * No stock readback of ARM token: next interrupt is already custom.
 */
static inline int dx_transaction(DuplexBus *b,unsigned slot,
 const uint8_t tx[DX_BYTES],uint8_t rx[DX_BYTES]){
 uint32_t v; uint8_t discard[3],dummy[3]={0},finish[3]={0x44,0x55,0x05};
 if(b->quarantined)return -1;
 if(!b->finish_ack||!dx_slot_valid(slot)||tx[128])return 0;
 *b->cache=UINT16_MAX;
 if(!b->read(b->ctx,DX_GATE,&v)||v)goto fault;
 if(!b->read(b->ctx,DX_MODE,&v))goto fault;
 if(v!=0x506c79)return 0;
 if(!b->read(b->ctx,DX_READY,&v)||v>1)goto fault;
 if(v)return 0;
 if(!b->write(b->ctx,DX_SLOT,slot)||!b->read(b->ctx,DX_SLOT,&v)||v!=slot)goto fault;
 /* From here onward no ordinary stock traffic until finish succeeds.
  * Successful wire completion is NOT proof that DSP accepted finish.
  * The subsequent status read is therefore conditional on a future
  * independently verified synchronization guarantee. */
 if(!b->write(b->ctx,DX_GATE,DX_ARM))goto fault;
 *b->cache=UINT16_MAX;
 if(!b->exchange(b->ctx,dummy,discard,3))goto fault;
 if(!b->exchange(b->ctx,tx,rx,DX_BYTES))goto fault;
 if(!b->exchange(b->ctx,finish,discard,3))goto fault;
 /* ACK must be sampled using a proven non-destructive stock command. */
 if(!b->finish_ack(b->ctx,&v)||v!=0x445506)goto fault;
 *b->cache=UINT16_MAX;
 if(!b->read(b->ctx,DX_GATE,&v)||v)goto fault;
 if(!b->read(b->ctx,DX_STATUS,&v)||v!=1)goto fault;
 if(rx[128])goto fault;
 if(!b->write(b->ctx,DX_READY,1))goto fault;
 *b->cache=UINT16_MAX;
 return 1;
fault:
 *b->cache=UINT16_MAX;b->quarantined=1;return -1;
}
