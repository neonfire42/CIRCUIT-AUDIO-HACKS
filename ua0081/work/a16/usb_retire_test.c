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
 Fake f;Engine x;init(&x,&f);
 unsigned in=ctl(130)/4;
 for(unsigned i=0;i<1000;i++){
   f.r[in]=ENABLE;
   assert(cancel_hw(&x,130)==0&&f.r[in]&DISABLE);
   f.r[in]=0; f.r[in+2]=0xc2;
   assert(cancel_hw(&x,130)==1);
   assert(quiet_hw(&x,130)==1&&f.r[in+2]==0xc0&&!x.disable_sent);
 }
 for(unsigned bit=0;bit<16;bit++){
   if(bit==1||bit==6||bit==7)continue;
   f.r[in+2]=0xc0|(1u<<bit);
   assert(!quiet_hw(&x,130));
 }
 f.r[in+2]=0xc0; f.r[in]=ENABLE;
 assert(!quiet_hw(&x,130));
 f.r[in]=0; f.queued=1;
 assert(!quiet_hw(&x,130));
 f.queued=0; f.r[RESETCTL/4]=0x20;
 assert(!quiet_hw(&x,130));
 assert(pending_endpoint_interrupts(2,0xc0)==0xc0);
 puts("1000 IN retirements passed with persistent NAK and FIFO flags; completion, errors and active transfers still block");
}
