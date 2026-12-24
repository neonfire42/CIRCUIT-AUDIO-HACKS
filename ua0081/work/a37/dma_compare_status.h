static unsigned dma_snapshot(uint8_t *p){
 State *s=bound_state();
 if(!s)return 0;
 volatile DmaCapture *d=&s->dma;
 uint32_t v[]={d->matched,d->used,d->fallback,d->reason,d->attempts,
 d->last_ticks,d->max_ticks,d->skipped,CAPTURE_SYSTICK_RELOAD+1u,d->first_diff,d->diff_count,d->reply_detail,d->shift_matches};
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=87;p[5]=4;
 unsigned n=6;
 for(unsigned i=0;i<13;i++)
   for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}
 p[n++]=247;return n;
}
