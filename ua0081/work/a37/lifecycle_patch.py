from probe import change

def apply(w):
 for f in (w/"a16/boot_region.h",w/"a17/verify_target.py"):
  f.write_text(f.read_text().replace("0x2004dc10","0x2004dbe8"))
 change(w/'a16/class_route.h','    s->play.pending&=~1u;', '    s->play.out_done++;\n    s->play.pending&=~1u;')
 p=w/'a37/usb_play.c'
 change(p,'unsigned opened,pending,serial,tag[2],failed;','unsigned opened,pending,serial,tag[2],failed;\n unsigned out_done,out_bytes,out_silent,out_queued,out_reject,out_arm,out_arm_fail,out_stale,opens,closes;')
 change(p,' if(u->failed||u->opened!=3',' if(!i)u->out_arm++;\n if(u->failed||u->opened!=3')
 change(p,'    u->pending&=~bit;u->failed=1;','    if(!i)u->out_arm_fail++;\n    u->pending&=~bit;u->failed=1;')
 change(p,' playback_alt(&u->queue,0);',' u->closes++;\n playback_alt(&u->queue,0);')
 change(p,'u->opened=3;playback_alt','u->opened=3;u->opens++;playback_alt')
 change(p,' unsigned i=ep==PB_FB,bit=1u<<i;',' unsigned i=ep==PB_FB,bit=1u<<i;\n if(!i){u->out_done++;u->out_bytes+=bytes;}')
 change(p,'!(u->pending&bit)||u->tag[i]!=tag)return STALL;','!(u->pending&bit)||u->tag[i]!=tag){if(!i)u->out_stale++;return STALL;}')
 change(p,' if(!i)playback_packet(&u->queue,u->queue.generation,ep,u->packet,bytes);',''' if(!i){
 unsigned h=u->queue.head,quiet=u->queue.silent_packets;
 int ok=playback_packet(&u->queue,u->queue.generation,ep,u->packet,bytes);
 if(!ok)u->out_reject++;
 else if(u->queue.silent_packets!=quiet)u->out_silent++;
 else if(u->queue.head!=h)u->out_queued++;
 }''')
STATUS='''static unsigned lifecycle_status(uint8_t *p){
 State *s=bound_state();if(!s)return 0;
 PlaybackUSB *u=&s->play;
 uint32_t v[]={u->out_done,u->out_bytes,u->out_silent,u->out_queued,u->out_reject,u->out_arm,u->out_arm_fail,u->out_stale,u->opens,u->closes,u->queue.generation,u->pending,u->queue.head-u->queue.tail};
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=97;p[5]=1;
 unsigned n=6;for(unsigned i=0;i<13;i++)for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}p[n++]=247;return n;
}'''
