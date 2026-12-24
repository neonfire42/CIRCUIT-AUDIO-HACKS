from probe import change
def install(a,c):
    r=a/'runtime.c'
    change(r,'exception!=93||ep!=130||','exception!=93||(ep!=130&&ep!=PB_FB&&ep!=PB_OUT)||')
    change(r,'otg_read(base,0x940)','otg_read(base,ctl(ep))')
    change(r,'otg_read(base,0x948)','otg_read(base,ctl(ep)+8)')
    change(r,'otg_read(base,0x818)&4u','otg_read(base,0x818)&(1u<<((ep&15)+(ep&128?0:16)))')
    change(a/'board.c','return ep==130?0:-1;', 'return ep==130?0:ep==2?1:ep==131?2:-1;')
    # Keep submit/finish capture-only. Only cancellation uses expanded indexes.
    change(a/'board.c','if(i<0||b->failed||!b->ctl.configured||(b->pending','if(i!=0||b->failed||!b->ctl.configured||(b->pending')
    change(a/'board.c','if(i<0||b->failed||!(b->pending','if(i!=0||b->failed||!(b->pending')
    change(a/'boot_region.h','s->e.ep.g.stopping!=3','s->e.ep.g.stopping!=3&&s->e.ep.g.stopping!=4')
    f=a/'class_route.h'
    change(f,'int route_setup(', '#include "../a37/retire.h"\nint route_setup(')
    change(f,'   int result=play_setup', '''   if(q[0]==1&&q[1]==11&&!q[2]&&!q[3]&&!q[5]&&!q[6]&&!q[7]&&s->play.queue.active){
      e->g.stopping=4;e->g.deadline=now+20;
      int stop=after(&s->e,pb_stop(s,now));
      if(stop==DEFER){e->reply_due=1;return CLASS_BUSY;}
      return stop==ACK?0:reject(e);
   }
   int result=play_setup''')
    change(f,' unsigned n=feedback?', ''' if(s->e.ep.g.stopping==4){
   s->play.pending&=~(1u<<feedback);
   return 0;
 }
 unsigned n=feedback?''')
    change(f,'   engine_poll(&s->e,tick());','''   {
     if(s->e.ep.g.stopping==4)pb_poll(s,tick());
     else engine_poll(&s->e,tick());
   }''')
