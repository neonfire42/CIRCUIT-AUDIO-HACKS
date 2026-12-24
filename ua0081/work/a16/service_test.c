#include "runtime.c"
#include <stdio.h>
#include <assert.h>
#include "mocks.h"
static unsigned overrun_during_read,padded_frames,dsp_sr;
static unsigned runflag,paused,held,published,consumed,overrun,packets;
static uint8_t samples[1024][3*DSP_PACKED_WORDS];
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
 else if(a==SR_ADDR)*v=dsp_sr;
 else if(a==0x3d82)*v=overrun;
 else if(a==0x3d83+consumed%4)*v=published>consumed;
 else {
   unsigned w=a-(0x3d90+64*(consumed%4));
   assert(w<DSP_PACKED_WORDS&&consumed<published);
   uint8_t *q=samples[consumed%1024]+3*w;
   *v=q[0]*65536u+q[1]*256u+q[2];
   if(overrun_during_read&&w==DSP_PACKED_WORDS-1)overrun=1;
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
 unsigned padding=b->ctl.dev.q.missing_frames-padded_frames;
 padded_frames=b->ctl.dev.q.missing_frames;
 assert(padding*4<=n);
 if(b->ctl.dev.rec==2){
   for(unsigned i=0;i<n-padding*4;i+=2){
     assert(buf[i]+256u*buf[i+1]==((packets*31337u)&65535));packets++;
   }
   for(unsigned i=n-padding*4;i<n;i++)assert(buf[i]==0);
 }
 return 0;
}
static int midi_setup(void *p,const uint8_t *q){assert(p&&q[4]==1);return 7;}
static int midi_in(void *p,uint8_t n){assert(p&&n==1);return 8;}
static int data(void *p,uint8_t *v,uint16_t n){assert(p&&v&&n);return 0;}
static unsigned statuses,halts;
static int status(void *p){assert(p);statuses++;return 0;}
static int halt(void *p,uint8_t n){assert(p&&(n==0||n==128));halts++;return 0;}
static uint8_t cfg[94];
static uint8_t *get(uint16_t *n){*n=94;return cfg;}
static int power(void *p){assert(p);return 0;}
static unsigned frames,reads,now_ms;
static int frame(void *p){assert(p);frames++;return 9;}
static unsigned tick(void){reads++;return now_ms;}
static int dispatch(void *p,uint8_t *q){assert(p&&q);return 11;}
static void pulse(State *s,void *p,unsigned now){
 now_ms=now;unsigned before=frames;
 assert(route_frame(s,p,frame,tick)==9&&frames==before+1);
}
static unsigned passes,loads;
static void original_pass(void){assert(!held);passes++;}
static State *loading;
static void original_load(unsigned n){
 assert(!held&&n<2);loads++;
 uintptr_t orig=n?0x08054efcu:0x080101f0u;
 uintptr_t chosen=select_program(loading,orig,0,0x0805cde0u);
 assert(chosen==(n?orig:0x0805cde0u));
 loading->main_loaded=chosen!=orig;
}
int main(int argc,char **argv){
 assert(argc==2);
 FILE *file=fopen(argv[1],"rb");assert(file);
 assert(!fseek(file,0x49a90,0)&&fread(cfg,1,94,file)==94);fclose(file);
 assert(fread(samples,1,sizeof samples,stdin)==sizeof samples);
 State state={0};Gate *g=&state.e.ep.g;Board *b=&g->a.board;
 g->context=b;g->quiet=quiet;g->cancel=cancel;g->a.rx_count=rx;
 b->usb=b;b->pcd=g;b->tx=fifo;b->send=usb;b->recv=io;
 b->open=open_ep;b->close=close_ep;b->flush=flush_ep;
 state.e.ep.data=data;state.e.ep.status=status;state.e.ep.halt=halt;
 assert(prepare_capture(&state,get,cfg));
 uint16_t length=0;
 assert(capture_get(&state,get,cfg,&length)==state.config&&length==193);
 configure(&b->ctl,1);
 uint8_t midi[]={1,11,0,0,1,0,0,0};
 assert(route_setup(&state,b,midi,0,midi_setup)==7&&route_in(&state,b,1,midi_in)==8);
 state.w=(Worker){.feed={.engine=&state.e,.ctx=b,.lock=enter,.unlock=leave,.read24=rd,.ack=ack},.command=command};
 loading=&state;
 assert(select_program(NULL,0x080101f0u,0,0x0805cde0u)==0x080101f0u);
 assert(select_program(&state,0x080101f0u,1,0x0805cde0u)==0x080101f0u);
 route_load(&state,1,original_load);
 assert(!route_worker(&state,original_pass)&&passes==1&&state.w.phase==BOOT);
 route_load(&state,0,original_load);
 assert(loads==2&&state.main_loaded);
 uint8_t q[]={1,11,1,0,3,0,0,0};
 assert(!route_worker(&state,original_pass));produce();assert(!route_worker(&state,original_pass)&&state.w.phase==PAUSED);
 assert(route_setup(&state,b,q,0,midi_setup)==0);
 assert(!route_worker(&state,original_pass)&&runflag);
 for(unsigned i=0;i<60000;i++){
   produce();if(i%2)produce();
   if(i%37!=20)assert(route_worker(&state,original_pass)>=0);
   assert(route_in(&state,b,2,midi_in)==0);
 }
 assert(!overrun&&!state.w.late&&packets+2*b->ctl.dev.q.ic==consumed*64&&published==90000);
 printf("60 s: %u produced, %u consumed, %u USB samples, %u queued samples\n",published,consumed,packets,2*b->ctl.dev.q.ic);
 b->first_faults=0;
 unsigned before=consumed;
 for(int i=0;i<5;i++)produce();
 assert(overrun&&route_worker(&state,original_pass)>0&&runflag&&!state.w.late&&consumed>before);
 assert((b->first_faults&0xff)==DSP_RING_FULL&&state.w.feed.overrun_seen);
 while(consumed<published){
   assert(route_in(&state,b,2,midi_in)==0);
   assert(route_worker(&state,original_pass)>=0&&runflag);
 }
 assert(packets+2*b->ctl.dev.q.ic==consumed*64);
 puts("A full ring dropped new blocks while older PCM drained in order");
 produce();produce();restart=3;
 before=consumed;
 assert(route_worker(&state,original_pass)<0&&state.w.late==1&&!b->ctl.dev.q.ic&&consumed==before+1);
 produce();assert(!route_worker(&state,original_pass)&&runflag);
 puts("Restart between reads blocked stale second block");
 produce();overrun_during_read=1;
 assert(route_worker(&state,original_pass)==1&&runflag&&state.w.late==1);
 assert(consumed==1&&b->ctl.dev.q.ic==32&&state.w.feed.overrun_seen);
 assert((b->first_faults&0xff)==DSP_RING_FULL);
 overrun_during_read=0;
 puts("Overrun during the final sample read preserved the published block and USB session");
 q[2]=0;cancel_status=0;ep0_begin(&state.e.ep);
 assert(route_setup(&state,b,q,60001,midi_setup)==1&&!statuses);
 assert(route_in(&state,b,2,midi_in)==0);
 pulse(NULL,b,60002);pulse(&state,&frames,60002);
 assert(!reads&&!statuses);
 pulse(&state,b,60002);assert(reads==1&&statuses==1);
 pulse(&state,b,60003);assert(reads==1&&statuses==1);
 assert(route_in(&state,b,1,midi_in)==8);
 puts("MIDI fallback and exactly one deferred USB status passed");
 assert(!route_worker(&state,original_pass)&&!runflag);produce();assert(!route_worker(&state,original_pass)&&state.w.phase==PAUSED);
 puts("Overflow, producer reset and stop passed");
 q[2]=1;
 assert(route_setup(&state,b,q,70000,midi_setup)==0);
 assert(active_capture(&state.w.feed));
 now_ms=70001;
 assert(!route_power(&state,b,1,power,tick)&&!active_capture(&state.w.feed));
 assert(!route_power(&state,b,0,power,tick)&&active_capture(&state.w.feed));
 q[2]=0;
 assert(route_setup(&state,b,q,70002,midi_setup)==1);
 now_ms=70009;
 assert(!route_power(&state,b,1,power,tick));
 pulse(&state,b,75009);assert(!b->failed&&state.e.ep.reply_due);
 assert(!route_power(&state,b,0,power,tick)&&g->deadline==75022);
 assert(route_in(&state,b,2,midi_in)==0);
 pulse(&state,b,75021);
 assert(!g->stopping&&statuses==2&&!halts);
 puts("Suspend pauses worker and preserves remaining shutdown deadline for 5 s");
 for(unsigned mode=0;mode<3;mode++){
   unsigned start=UINT32_MAX-9;
   q[2]=1;ep0_begin(&state.e.ep);
   assert(route_setup(&state,b,q,start-1,midi_setup)==0);
   q[2]=0;ep0_begin(&state.e.ep);
   assert(route_setup(&state,b,q,start,midi_setup)==1);
   for(unsigned ms=1;ms<20;ms++)pulse(&state,b,start+ms);
   assert(state.e.ep.g.stopping&&!halts);
   if(mode<2){
     if(mode==1){
       uint8_t device[]={128,6,0,1,0,0,18,0};
       assert(route_dispatch(&state,&frames,device,dispatch)==11&&state.e.ep.reply_due);
       assert(route_dispatch(&state,b,device,dispatch)==11&&!state.e.ep.reply_due);
     }
     assert(route_in(&state,b,2,midi_in)==0);
     pulse(&state,b,start+19);
     assert(!state.e.ep.g.stopping&&statuses==3&&!halts);
   }else{
     pulse(&state,b,start+20);
     pulse(&state,b,start+21);
     assert(halts==2&&statuses==3&&b->failed);
   }
 }
 puts("Stock frame callback preserved, stalled stream timed out without audio IRQ");
 puts("Rollover, superseded status, 19 ms completion and 20 ms timeout passed");
 Worker wrong=state.w;
 wrong.phase=WAIT_IDLE;wrong.waits=0;wrong.epoch=0;
 dsp_sr=SR_SA;paused=1;runflag=0;b->first_faults=0;
 assert(service(&wrong)==-1&&wrong.phase==STOPPED&&!runflag);
 assert((b->first_faults&255)==DSP_ARITHMETIC_MODE);
 puts("An incompatible DSP arithmetic mode prevented capture from starting");
}
