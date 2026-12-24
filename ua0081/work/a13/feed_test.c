#include "feed.c"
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
static uint8_t frames[1024][3*DSP_PACKED_WORDS];
static unsigned block,locked,reads,acks,mode;
static void enter(void *v){assert(v&&!locked);locked=1;}
static void leave(void *v){assert(v&&locked);locked=0;}
static int rd(void *v,unsigned addr,uint32_t *p){
 Engine *x=v;assert(!locked);reads++;
 if(addr==0x3d82){*p=0;return 1;}
 if(addr==0x3d83+block%4){*p=1;return 1;}
 unsigned k=addr-(0x3d90+64*(block%4));assert(k<DSP_PACKED_WORDS);
 if(k==21&&mode==1)return 0;
 if(k==21&&mode==2)x->ep.g.a.board.ctl.epoch[0]++;
 uint8_t *b=frames[block%1024]+3*k;
 *p=b[0]*65536u+b[1]*256u+b[2];
 if(k==DSP_PACKED_WORDS-1&&mode==4)*p|=1;
 return 1;
}
static int ack(void *v,unsigned addr){
 assert(v&&!locked&&addr==0x3d83+block%4);acks++;return mode!=3;
}
int main(void){
 assert(fread(frames,1,sizeof frames,stdin)==sizeof frames);
 Engine x={0};x.ep.owned=1;
 AudioIRQ *a=&x.ep.g.a;Board *b=&a->board;
 b->usb=b;b->pcd=a;b->tx=fifo;b->send=b->recv=io;
 b->open=op;b->close=b->flush=close_ep;a->rx_count=count;
 assert(allocate_audio(b));configure(&b->ctl,1);
 assert(alt(a,3,1)==ACK);
 Feed f={.engine=&x,.ctx=&x,.read24=rd,.ack=ack,.lock=enter,.unlock=leave};
 unsigned rx=0;
 for(unsigned ms=0;ms<60000;ms++){
   for(unsigned j=0;j<1+ms%2;j++,block++)assert(feed_block(&f)==1);
   assert(engine_irq(&x,b,1,2)==HANDLED);
   if(b->ctl.dev.rec==2){
     for(unsigned i=0;i<lengths[0];i+=2){
       assert((b->in[i]+256*b->in[i+1])==((rx*31337u)&65535));rx++;
     }
   }
 }
 assert(rx+b->ctl.dev.q.ic*2==block*64&&reads==(DSP_PACKED_WORDS+2)*block&&acks==block);
 printf("%u blocks; %u PCM samples checked, %u queued\n",block,rx,b->ctl.dev.q.ic*2);
 for(mode=1;mode<=4;mode++){
    f.halt=0;f.slot=block%4;
    unsigned before=b->ctl.dev.q.ic,acks_before=acks;
    assert(feed_block(&f)==-1&&f.halt&&before==b->ctl.dev.q.ic&&!locked);
    if(mode==4)assert(acks==acks_before&&(b->first_faults&0xff)==DSP_PAYLOAD);
    b->first_faults=0;
 }
 assert(f.discarded==1);
 puts("Mid-read failure, stream replacement, uncertain ACK and malformed packing passed");
}
