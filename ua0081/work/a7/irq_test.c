#include "irq.c"
#include <assert.h>
#include <stdio.h>
static unsigned lengths[3],incoming=192,fail;
static uint32_t op(void *h,uint8_t e,uint8_t type,uint16_t n){
 assert(h&&channel(e)>=0&&type==1&&n);return 0;
}
static uint32_t fifo(void *h,uint8_t e,uint16_t n){assert(h&&e&&n);return 0;}
static uint32_t close_ep(void *h,uint8_t e){assert(h&&channel(e)>=0);return 0;}
static uint32_t io(void *h,uint8_t e,uint8_t *p,uint32_t n){
 assert(h&&p&&channel(e)>=0);lengths[channel(e)]=n;return e==fail;
}
static uint32_t count(void *h,uint8_t e){assert(h&&e==2);return incoming;}
static int alt(AudioIRQ *a,unsigned i,unsigned v){
 uint8_t q[8]={1,11,v,0,i,0,0,0},reply=0;return audio_setup(a,q,&reply);
}
int main(void){
 AudioIRQ a={.rx_count=count};Board *b=&a.board;
 b->usb=b;b->pcd=&a;b->tx=fifo;b->send=b->recv=io;
 b->open=op;b->close=b->flush=close_ep;
 assert(allocate_audio(b));configure(&b->ctl,1);
 assert(alt(&a,3,1)==ACK&&alt(&a,4,1)==ACK&&b->pending==7);
 unsigned sent=0,received=0,rendered=0,recorded=0;
 for(unsigned ms=0;ms<60000;ms++){
    assert(!in_done(&a,b,1,0)&&!out_done(&a,b,1,0)&&!in_done(&a,b,0,0));
    assert(!out_done(&a,&a.stale,2,0));
    for(unsigned j=0;j<96;j++){
       uint16_t v=sent++;
       b->out[2*j]=v;b->out[2*j+1]=v>>8;
    }
    assert(out_done(&a,b,2,b->token[1])==HANDLED);
    for(unsigned j=0;j<1+ms%2;j++){
       int16_t pcm[32*CAP],ret[64];
       for(unsigned k=0;k<32*CAP;k++)pcm[k]=recorded++;
       assert(record32(&b->ctl.dev,pcm));
       if(render32(&b->ctl.dev,ret)){
          for(unsigned k=0;k<64;k++)assert((uint16_t)ret[k]==(uint16_t)rendered++);
       }else assert(ms<4);
    }
    unsigned t=b->token[0];
    assert(in_done(&a,b,2,t)==HANDLED);
    if(b->ctl.dev.rec==2){
       for(unsigned j=0;j<lengths[0];j+=2)
        assert((b->in[j]+256*b->in[j+1])==(uint16_t)received++);
    }
    if(ms%8==0)assert(in_done(&a,b,3,b->token[2])==HANDLED&&lengths[2]==3);
    assert(in_done(&a,b,2,t)==HANDLED&&b->pending==7);
 }
 assert(a.stale==60000&&!a.rejected&&!a.failed_submit);
 assert(received+b->ctl.dev.q.ic*CAP==recorded);
 assert(rendered+b->ctl.dev.q.oc*2==sent);
 incoming=197;
 assert(out_done(&a,b,2,b->token[1])==HANDLED&&a.rejected==1&&b->pending==7);
 assert(alt(&a,4,0)==ACK&&b->pending==1);
 fail=131;assert(alt(&a,4,1)==STALL&&b->pending==1&&a.failed_submit==1);
 configure(&b->ctl,0);assert(!b->pending);
 printf("%d channels, %u capture and %u playback samples checked; stale IRQ, malformed OUT, failure cleanup OK\n",CAP,received,rendered);
}
