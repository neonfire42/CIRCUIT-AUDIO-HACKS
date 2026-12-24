static unsigned pb_snapshot(uint8_t *p){
 State *s=bound_state();
 if(!s)return 0;
 PlaybackUSB *u=&s->play;
 Playback *q=&u->queue;
 uint32_t v[]={q->active|(s->tx.mode<<1),q->head,q->tail,q->gap,s->sent_blocks,s->pump.stream.running,
 u->failed,s->pump.stream.failed,s->w.probe,s->tx.writes,s->tx.hits};
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=87;p[5]=6;
 unsigned n=6;
 for(unsigned i=0;i<11;i++)for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}
 p[n++]=247;return n;
}
