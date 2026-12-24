/* Included before the class routes. Serialize SETUP, SOF and completions.
   Never manufacture a generation token to clear an outstanding transfer.
   A stop must drain both directions before reusing either buffer. */
static int pb_stop(State *s,unsigned now){
 Gate *g=&s->e.ep.g;
 PlaybackUSB *p=&s->play;
 Board *b=&g->a.board;
 if(g->stopping!=4||b->failed||!g->quiet||!g->cancel)return STALL;
 if(now-g->deadline<0x80000000u)return poison(g,USB_STOP_TIMEOUT);
 for(unsigned i=0;i<2;i++){
    unsigned bit=1u<<i;
    uint8_t ep=i?PB_FB:PB_OUT;
    if(p->pending&bit){
        int done=g->cancel(g->context,ep);
        if(done<0)return poison(g,USB_CANCEL);
        if(!done)return DEFER;
        p->pending&=~bit;
    }
    int quiet=g->quiet(g->context,ep);
    if(quiet<0)return poison(g,USB_IDLE);
    if(!quiet)return DEFER;
 }
 g->stopping=0;
 return retire_play(b,p)?ACK:poison(g,USB_CLOSE);
}
static void pb_poll(State *s,unsigned now){
 EP0 *e=&s->e.ep;
 int result=after(&s->e,pb_stop(s,now));
 if(result==DEFER||!e->reply_due)return;
 e->reply_due=0;
 if(result!=ACK||e->status(e->g.a.board.usb))reject(e);
}
