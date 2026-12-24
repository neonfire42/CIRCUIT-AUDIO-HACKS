#include <assert.h>
#include <stdio.h>
#include "cancel.c"
typedef struct {uint32_t r[1024];int queued;unsigned req,rel;} Fake;
static uint32_t read32(void *v,unsigned a){
 Fake *f=v;assert(a<4096&&a%4==0&&a!=0x20);return f->r[a/4];
}
static void write32(void *v,unsigned a,uint32_t n){
 Fake *f=v;assert(a==0x804||a==0xb40||a==0xb48||a==0x940||a==0x948||a==0x960||a==0x968);
 if(a==0x804){
   if(n&REQ)f->req++;
   if(n&RELEASE){f->rel++;f->r[INTSTS/4]&=~GLOBAL;n&=~ACTIVE;}
   f->r[a/4]=n&~(REQ|RELEASE);
 }else if(a&8){assert(n==2);f->r[a/4]&=~n;}
 else f->r[a/4]=n;
}
static int drained(void *v,uint8_t ep){assert(channel(ep)>=0);return !((Fake*)v)->queued;}
static void init(Engine *x,Fake *f){
 *x=(Engine){.rd=read32,.wr=write32,.hw=f,.drained=drained};
 *f=(Fake){0};attach_cancel(x);x->ep.owned=1;
}
int main(void){
 Fake f;Engine x;
 for(int k=0;k<1000;k++){
  init(&x,&f);
  uint8_t ep=k%3==0?2:k%3==1?130:131;
  unsigned a=ctl(ep)/4;f.r[a]=ENABLE|196;
  assert(cancel_hw(&x,ep)==0);
  if(ep==2){
   assert(f.req==1&&cancel_hw(&x,2)==0&&!(f.r[a]&DISABLE));
   f.r[INTSTS/4]|=GLOBAL;f.r[DEVICECTL/4]|=ACTIVE;
   assert(cancel_hw(&x,2)==0);
  }
  assert(f.r[a]&DISABLE);
  f.r[a]=196;f.r[a+2]=3;
  assert(cancel_hw(&x,ep)==1&&f.req==f.rel);
  assert(quiet_hw(&x,ep)==0&&f.r[a+2]==1);
  f.r[a+2]=0;f.queued=1;assert(!quiet_hw(&x,ep));
  f.queued=0;assert(quiet_hw(&x,ep)==1&&!x.disable_sent);
 }
 init(&x,&f);f.r[0xb40/4]=ENABLE;f.r[DEVICECTL/4]=ACTIVE;
 assert(cancel_hw(&x,2)<0&&!f.req&&!f.rel);
 init(&x,&f);f.r[0xb40/4]=ENABLE;
 assert(!cancel_hw(&x,2));x.ep.g.stopping=4;x.ep.g.deadline=20;
 engine_poll(&x,20);assert(f.req==1&&f.rel==1&&x.ep.g.a.board.failed);
 init(&x,&f);f.r[0xb40/4]=ENABLE;assert(!cancel_hw(&x,2));
 engine_retire(&x);assert(f.req==1&&f.rel==1);
 init(&x,&f);f.r[0xb40/4]=ENABLE;
 Board *b=&x.ep.g.a.board;
 b->usb=b;b->ctl.configured=1;b->pending=2;x.ep.g.stopping=4;
 assert(!cancel_hw(&x,2)&&x.owns);
 f.r[0xb40/4]=0;
 assert(engine_irq(&x,b,0,2)==HANDLED&&!x.owns&&f.rel==1&&!b->pending);
 assert(quiet_hw(&x,2)==1&&f.rel==1);
 f.r[0xb48/4]=128;assert(!quiet_hw(&x,2));
 init(&x,&f);f.r[0xb40/4]=ENABLE;f.r[INTMASK/4]=GLOBAL;
 assert(cancel_hw(&x,2)<0&&!f.req);
 puts("Register model: 1000 cancellations, shared queue, timeout, foreign pause and reset checks passed");
}
