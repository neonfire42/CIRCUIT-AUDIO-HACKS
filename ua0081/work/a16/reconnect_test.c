#include "runtime.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mocks.h"
static uint8_t cfg[94];
static unsigned idle,run,reply,retired,ready;
static uint8_t *get(uint16_t *n){*n=94;return cfg;}
static void lock(void *p){assert(p);}
static int command(void *p,unsigned addr,unsigned v){
 assert(p&&addr==RUN_ADDR);run=v;if(v)idle=0;return 1;
}
static int read_idle(void *p,unsigned addr,uint32_t *v){
 assert(p&&(addr==IDLE_ADDR||addr==SR_ADDR));*v=addr==IDLE_ADDR?idle:0;return 1;
}
static int drained(void *p){assert(p);return ready;}
static int status(void *p){assert(p);reply++;return 0;}
static int data(void *p,uint8_t *v,uint16_t n){assert(p&&v&&n);return 0;}
static int halt(void *p,uint8_t ep){assert(p&&(ep==128||!ep));return 0;}
static int stock(void *p){assert(p);retired++;return 13;}
static int reset(void *p){assert(p);return 0;}
static int init(void *p,uint8_t cfgnum){assert(p&&cfgnum==1);return 0;}
static void start(State *s){
 Gate *g=&s->e.ep.g;Board *b=&g->a.board;
 g->context=b;g->quiet=quiet;g->cancel=cancel;g->a.rx_count=rx;
 b->usb=b;b->pcd=g;b->tx=fifo;b->send=io;b->recv=io;
 b->open=open_ep;b->close=close_ep;b->flush=flush_ep;
 s->e.ep.data=data;s->e.ep.status=status;s->e.ep.halt=halt;
 s->w.feed=(Feed){.engine=&s->e,.ctx=b,.read24=read_idle,.lock=lock,.unlock=lock};
 s->w.command=command;
 assert(prepare_capture(s,get,cfg));
 uint16_t n=0;
 assert(capture_get(s,get,cfg,&n)==s->config);
 assert(!route_reset(s,b,reset)&&s->e.ep.owned&&!s->advertised);
 assert(!route_init(s,b,1,init)&&!b->ctl.configured);
 assert(capture_get(s,get,cfg,&n)==s->config&&n==193);
 assert(!route_init(s,b,1,init)&&b->ctl.configured);
 idle=1;assert(!service(&s->w)&&!service(&s->w)&&s->w.phase==PAUSED);
 uint8_t q[]={1,11,1,0,3,0,0,0};
 assert(engine_setup(&s->e,b,q,0)==CLASS_OK);
 assert(!service(&s->w)&&run&&b->pending);
 for(unsigned i=0;i<192;i++)assert(!b->in[i]);
}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);
 assert(!fseek(f,0x49a90,0)&&fread(cfg,1,94,f)==94);fclose(f);
 State s={0};Board *b=&s.e.ep.g.a.board;
 for(unsigned i=0;i<1000;i++){
   start(&s);
   assert(route_loss(&s,&reply,stock)==13&&s.e.ep.owned);
   int16_t pcm[64]={42};assert(record32(&b->ctl.dev,pcm));
   if(i%2){
     uint8_t q[]={1,11,0,0,3,0,0,0};
     assert(engine_setup(&s.e,b,q,1)==CLASS_BUSY&&s.e.ep.reply_due);
   }
   unsigned epoch=b->ctl.epoch[0];
   assert((i%2?route_reset:route_loss)(&s,b,stock)==13&&!s.e.ep.owned);
   assert(route_loss(&s,b,stock)==13&&b->ctl.epoch[0]==epoch+1);
   assert(!s.e.ep.reply_due&&!b->ctl.dev.q.ic&&b->pending);
   assert(engine_poll(&s.e,30)==STOCK&&!reply);
   ready=1;assert(!cold_reclaim(&s,b,drained));
   assert(!service(&s.w)&&!run&&s.w.phase==WAIT_IDLE);
   assert(!cold_reclaim(&s,b,drained));
   idle=1;assert(!service(&s.w)&&s.w.phase==PAUSED);
   ready=0;assert(!cold_reclaim(&s,b,drained));
   active[130]=0;ready=1;
   assert(cold_reclaim(&s,b,drained));
   for(unsigned k=0;k<sizeof s;k++)assert(!((unsigned char*)&s)[k]);
 }
 assert(retired==3000&&count==1000);
 puts("1000 simulated cold reinitializations, including 500 pending stops, passed");
}
