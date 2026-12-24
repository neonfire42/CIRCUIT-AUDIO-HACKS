from probe import change

def apply(w):
 for f in (w/'a16/boot_region.h',w/'a17/verify_target.py'):
  f.write_text(f.read_text().replace('0x2004dbe8','0x2004dbc8'))
 p=w/'a37/playback.c'
 change(p,'unsigned active,primed,quiet_frames,silent_packets;','unsigned active,primed,quiet_frames,silent_packets;\n unsigned overflow,invalid,flush_frames,flush_gap,flush_under,high,ready_busy,pulls;')
 change(p,'PB_STORE(p->gap,p->gap+1u);return 0;','p->invalid++;PB_STORE(p->gap,p->gap+1u);return 0;')
 change(p,'if(h-PB_LOAD(p->tail)>PB_CAP-n/4){','if(h-PB_LOAD(p->tail)>PB_CAP-n/4){\n        p->overflow++;')
 change(p,'PB_STORE(p->head,h);','PB_STORE(p->head,h);\n    unsigned fill=h-PB_LOAD(p->tail);if(fill<=PB_CAP&&fill>p->high)p->high=fill;')
 change(p,'uint32_t t=p->tail,g=PB_LOAD(p->gap),h=PB_LOAD(p->head);','p->pulls++;\n    uint32_t t=p->tail,g=PB_LOAD(p->gap),h=PB_LOAD(p->head);')
 change(p,'if(g!=p->observed||p->primed)PB_STORE(p->tail,h);','if(g!=p->observed||p->primed){p->flush_frames+=h-t;if(g!=p->observed)p->flush_gap++;else p->flush_under++;PB_STORE(p->tail,h);}')
 change(w/'a37/stock_stream.c','if(ready)return PB_WAIT;','if(ready){p->ready_busy++;return PB_WAIT;}')
STATUS='''static unsigned queue_status(uint8_t *p){
 State *s=bound_state();if(!s)return 0;Playback *q=&s->play.queue;
 uint32_t v[]={q->overflow,q->invalid,q->flush_frames,q->flush_gap,q->flush_under,q->high,q->ready_busy,q->pulls,s->tx_poll.reads,s->tx_poll.deferred,q->head,q->tail,q->generation};
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=98;p[5]=1;
 unsigned n=6;for(unsigned i=0;i<13;i++)for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}p[n++]=247;return n;
}'''
