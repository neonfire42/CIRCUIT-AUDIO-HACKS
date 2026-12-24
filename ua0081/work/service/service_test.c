#include "service.c"
#include <stdio.h>
#include <assert.h>
#include "mocks.h"
static unsigned runflag,paused,held,published,consumed,overrun,packets;
static uint8_t samples[1024][129];
static void enter(void *p){assert(p&&!held);held=1;}
static int restart;
static void leave(void *p){
 assert(p&&held);held=0;
 if(restart&&!--restart){
   Board *b=p;
   b->ctl.epoch[0]++;
   set_alt(&b->ctl.dev,3,1);
 }
}
static int command(void *p,unsigned a,unsigned v){
 assert(p&&!held&&a==RUN_ADDR&&v<=1);runflag=v;return 1;
}
static int rd(void *p,unsigned a,uint32_t *v){
 assert(p&&!held);
 if(a==IDLE_ADDR)*v=paused;
 else if(a==0x3d82)*v=overrun;
 else if(a==0x3d83+consumed%4)*v=published>consumed;
 else {
   unsigned w=a-(0x3d90+64*(consumed%4));
   assert(w<43&&consumed<published);
   uint8_t *q=samples[consumed%1024]+3*w;
   *v=q[0]*65536u+q[1]*256u+q[2];
 }
 return 1;
}
static int ack(void *p,unsigned a){
 assert(p&&!held&&a==0x3d83+consumed%4);consumed++;return 1;
}
static void produce(void){
 if(!runflag){paused=1;published=consumed=overrun=0;return;}
 paused=0;
 if(published-consumed==4)overrun=1;else published++;
}
static uint32_t usb(void *p,uint8_t ep,uint8_t *buf,uint32_t n){
 Board *b=p;assert(ep==130&&n>=188&&n<=196);
 if(b->ctl.dev.rec==2)for(unsigned i=0;i<n;i+=2){
   assert(buf[i]+256u*buf[i+1]==((packets*31337u)&65535));packets++;
 }
 return 0;
}
int main(void){
 assert(fread(samples,1,sizeof samples,stdin)==sizeof samples);
 Engine e={0};Gate *g=&e.ep.g;Board *b=&g->a.board;
 g->context=b;g->quiet=quiet;g->cancel=cancel;g->a.rx_count=rx;
 b->usb=b;b->pcd=g;b->tx=fifo;b->send=usb;b->recv=io;
 b->open=open_ep;b->close=close_ep;b->flush=flush_ep;
 assert(allocate_audio(b));configure(&b->ctl,1);e.ep.owned=1;
 Worker w={.feed={.engine=&e,.ctx=b,.lock=enter,.unlock=leave,.read24=rd,.ack=ack},.command=command};
 uint8_t q[]={1,11,1,0,3,0,0,0};
 assert(!service(&w));produce();assert(!service(&w)&&w.phase==PAUSED);
 assert(engine_setup(&e,b,q,0)==CLASS_OK);
 assert(!service(&w)&&runflag);
 for(unsigned i=0;i<60000;i++){
   produce();if(i%2)produce();
   if(i%37!=20)assert(service(&w)>=0);
   assert(engine_irq(&e,b,1,2)==HANDLED);
 }
 assert(!overrun&&!w.late&&packets+2*b->ctl.dev.q.ic==consumed*64&&published==90000);
 printf("60 s: %u produced, %u consumed, %u USB samples, %u queued samples\n",published,consumed,packets,2*b->ctl.dev.q.ic);
 for(int i=0;i<5;i++)produce();
 assert(service(&w)<0&&!runflag&&w.late==1);
 produce();assert(!service(&w)&&runflag&&!overrun);
 produce();produce();restart=3;
 assert(service(&w)<0&&w.late==2&&!b->ctl.dev.q.ic&&consumed==1);
 produce();assert(!service(&w)&&runflag);
 puts("Restart between reads blocked stale second block");
 q[2]=0;cancel_status=1;assert(engine_setup(&e,b,q,60001)==CLASS_OK);
 assert(!service(&w)&&!runflag);produce();assert(!service(&w)&&w.phase==PAUSED);
 puts("Overflow, producer reset and stop passed");
}
