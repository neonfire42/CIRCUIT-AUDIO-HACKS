static unsigned pb_snapshot(uint8_t *p){
 State *s=bound_state();
 if(!s)return 0;
 PlaybackUSB *u=&s->play;
 Playback *q=&u->queue;
 uint32_t v[]={q->active,q->head,q->tail,q->gap,s->sent_blocks,s->pump.stream.running,
 u->failed,s->pump.stream.failed,s->w.probe,u->pending,(q->silent_packets&0x3fffffff)|(s->burst_state<<30)};
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=87;p[5]=5;
 unsigned n=6;
 for(unsigned i=0;i<11;i++)for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}
 p[n++]=247;return n;
}
