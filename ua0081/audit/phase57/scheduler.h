#pragma once
/* Caller owns DSP task lock and serializes stream lifecycle. A negative
 * return MUST stop all DSP traffic, including legacy workers, until reset.
 * Capture admission must establish immutable slot ownership and sink space.
 */
typedef struct { unsigned slot, epoch; } CaptureReservation;
typedef struct {
 void *ctx;
 int (*reserve)(void *,CaptureReservation *);
 int (*transfer)(void *,unsigned,const uint8_t *,uint8_t *);
 int (*retire)(void *,const CaptureReservation *);
 int (*publish)(void *,const CaptureReservation *,const uint8_t *);
 void (*cancel)(void *,const CaptureReservation *);
 void (*poison)(void *);
 unsigned quarantined;
} DxScheduler;
static inline int dx_schedule(DxScheduler *s,Playback *p,uint8_t tx[129],uint8_t rx[129]){
 CaptureReservation c; PbReservation r={0};
 if(s->quarantined)return -1;
 if(!pb_reserve(p,&r,tx))return 0;
 if(!s->reserve(s->ctx,&c)){pb_abort(&r);return 0;}
 int result=s->transfer(s->ctx,c.slot,tx,rx);
 if(result==0){pb_abort(&r);s->cancel(s->ctx,&c);return 0;}
 /* Once delivery is confirmed OR uncertain, never replay this block.
  * Commit before capture retirement; failure is terminal for this session. */
 int committed=pb_commit(p,&r);
 if(result!=1||!committed)goto fault;
 if(!s->retire(s->ctx,&c))goto fault;
 if(!s->publish(s->ctx,&c,rx))goto fault;return 1;
fault:
 s->quarantined=1;s->poison(s->ctx);return -1;
}
