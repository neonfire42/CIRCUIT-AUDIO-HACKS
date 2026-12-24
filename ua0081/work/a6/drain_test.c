#include <assert.h>
#include <stdio.h>
#include "drain.c"
static unsigned active[256],count,blocked;
static uint32_t open_ep(void *c,uint8_t e,uint8_t type,uint16_t size){
 assert(c&&type==1&&size&&!active[e]);active[e]=1;return 0;
}
static uint32_t close_ep(void *c,uint8_t e){
 assert(c&&active[e]);active[e]=0;return 0;
}
static uint32_t flush_ep(void *c,uint8_t e){assert(c&&(e&128));return 0;}
static uint32_t fifo(void *c,uint8_t e,uint16_t n){assert(c&&e&&n);return 0;}
static uint32_t io(void *c,uint8_t e,uint8_t *p,uint32_t n){
 assert(c&&active[e]&&p&&n);count++;return 0;
}
static uint32_t rx(void *c,uint8_t e){assert(c&&e==2);return 192;}
static int quiet(void *c,uint8_t e){assert(c&&active[e]);return e!=blocked;}
static int cancel_status;
static int cancel(void *c,uint8_t e){assert(c&&active[e]);return cancel_status;}
static int alt(Gate *g,unsigned iface,unsigned value,unsigned now){
 uint8_t q[]={1,11,value,0,iface,0,0,0},r=0;
 return gated_setup(g,q,&r,now);
}
int main(void){
 Gate g={0};Board *b=&g.a.board;
 g.context=b;g.quiet=quiet;g.a.rx_count=rx;
 b->usb=b;b->pcd=&g;b->tx=fifo;b->send=b->recv=io;
 b->open=open_ep;b->close=close_ep;b->flush=flush_ep;
 assert(allocate_audio(b));configure(&b->ctl,1);
 assert(hardware_busy(1u<<31,0,0)&&hardware_busy(0,1,0)&&hardware_busy(0,0,32));
 assert(!hardware_busy(0,0,0));
 for(unsigned i=0;i<1000;i++){
   unsigned now=0xfffffff8u+i*40;
   assert(alt(&g,3,1,now)==ACK&&alt(&g,4,1,now)==ACK);
   assert(alt(&g,4,0,now)==DEFER);
   assert(alt(&g,1,0,now)==FORWARD&&!direct_irq(&g,b,1,1));
   assert(alt(&g,4,1,now)==STALL);
   unsigned n=count;
   assert(direct_irq(&g,b,i%2,2+i%2)==HANDLED);
   assert(service_stop(&g,now+1)==DEFER);
   assert(direct_irq(&g,b,1-i%2,3-i%2)==HANDLED);
   assert(count==n&&b->pending==1);
   blocked=131;assert(service_stop(&g,now+2)==DEFER);
   assert(direct_irq(&g,b,1,3)==HANDLED&&count==n);
   assert(direct_irq(&g,b,1,2)==HANDLED&&count==n+1);
   blocked=0;assert(service_stop(&g,now+9)==ACK);
   assert(alt(&g,3,0,now+10)==DEFER);
   assert(direct_irq(&g,b,1,2)==HANDLED&&!b->pending);
   assert(service_stop(&g,now+11)==ACK);
 }
 g.cancel=cancel;
 assert(alt(&g,4,1,0)==ACK&&alt(&g,4,0,1)==DEFER);
 cancel_status=1;blocked=2;assert(service_stop(&g,3)==DEFER&&!b->pending);
 blocked=0;assert(service_stop(&g,4)==ACK&&!active[2]&&!active[131]);
 assert(alt(&g,3,1,5)==ACK);
 cancel_status=-1;assert(alt(&g,3,0,6)==STALL&&b->failed);
 assert(alt(&g,3,1,7)==STALL);
 puts("No-poll cancellation and failure lockout passed");
 /* Cold reset the test doubles for the independent timeout case. */
 active[130]=0;b->failed=0;b->pending=0;g.stopping=0;g.cancel=0;
 set_alt(&b->ctl.dev,3,0);
 assert(alt(&g,3,1,0)==ACK&&alt(&g,3,0,1)==DEFER);
 assert(service_stop(&g,21)==STALL&&b->failed&&alt(&g,3,1,22)==STALL);
 printf("%d channels: 1000 untagged shutdown cycles, timeout and rollover passed\n",CAP);
}
