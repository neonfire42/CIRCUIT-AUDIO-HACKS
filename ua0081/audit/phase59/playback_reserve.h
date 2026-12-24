#pragma once
/* Include after playback.c. Single task consumer; lifecycle must be quiesced.
 * Producer may append while reservation is live; tail remains pinned. */
typedef struct { uint32_t tail, generation, gap; unsigned live; } PbReservation;
static inline int pb_reserve(Playback *p,PbReservation *r,uint8_t tx[129]){
 if(r->live)return 0;
 uint32_t t=PB_LOAD(p->tail),g=PB_LOAD(p->gap),h=PB_LOAD(p->head);
 if(g!=p->observed || h-t>PB_CAP || h-t<(PB_LOAD(p->primed)?PB_BLOCK:PB_PRIME))return 0;
 for(unsigned i=0;i<PB_BLOCK;i++){
  uint32_t v=p->sample[(t+i)&(PB_CAP-1)];
  tx[4*i]=v>>8;tx[4*i+1]=v;tx[4*i+2]=v>>24;tx[4*i+3]=v>>16;
 }
 tx[128]=0;
 if(PB_LOAD(p->gap)!=g)return 0;
 *r=(PbReservation){t,p->generation,g,1};return 1;
}
static inline int pb_commit(Playback *p,PbReservation *r){
 if(!r->live)return 0;
 r->live=0;
 if(!p->active||p->generation!=r->generation||PB_LOAD(p->tail)!=r->tail)return 0;
 /* A producer gap during DMA does not undo audio already delivered.
    Leave observed unchanged so the next worker handles discontinuity. */
 PB_STORE(p->tail,r->tail+PB_BLOCK);PB_STORE(p->primed,1);return 1;
}
static inline void pb_abort(PbReservation *r){r->live=0;}
