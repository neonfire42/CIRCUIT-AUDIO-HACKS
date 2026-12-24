#define AUDIO_SPLIT
#define AUDIO_LEAN
#define AUDIO_STREAM_BURST
#define AUDIO_BURST_PROBE
#define A17_DSP_CAPTURE_REPLAY
#define AUDIO_QUEUE_FRAMES 1152
#define AUDIO_PRIME_FRAMES 1088
#define AUDIO_LOW_WATERMARK 1056
#define AUDIO_HIGH_WATERMARK 1120
#include "../a16/feed.c"
#include "../a16/dsp_wire_read.h"
#include "burst.h"
#include "split_reader.h"
#include <assert.h>
#include <stdio.h>
static unsigned active,next,acks,count,fail,slot,epoch,base;
static uint16_t cache;
static int begin(void *p){(void)p;assert(!active);active=1;next=99;return 1;}
static int exchange(void *p,const uint8_t *tx,uint8_t *rx){
 (void)p;assert(active);
 if(++count==fail)return 0;
 if(next==99){
   assert(tx[0]==128);
   next=(tx[1]*256u+tx[2])-slot_payload(slot);
   assert(next==0||next==22);
 }else{
   assert(next<43&&tx[0]==64&&!tx[1]&&!tx[2]);
   for(unsigned k=0;k<3;k++){
     unsigned i=next*3+k;
     uint16_t v=(base+i/2)*31337u;
     rx[k]=i==128?0:(i&1?v:v>>8);
   }
   next++;
 }
 return 1;
}
static int end(void *p){(void)p;assert(active&&cache==UINT16_MAX);active=0;return 1;}
static int stream_payload(Feed *f){
 DspWire wire={0,begin,exchange,end,&cache};
 return split_payload(&wire,&f->engine->ep.g.a.board.ctl.dev.q,f->slot,epoch,f->pcm);
}
static int compare_payload(Feed *f){(void)f;assert(0);return 0;}
static void guard(void *p){(void)p;}
static int ack(void *p,unsigned addr){(void)p;assert(!active&&addr==slot_ready(slot));acks++;return 1;}
static int read24(void *p,unsigned addr,uint32_t *v){(void)p;*v=addr==slot_ready(slot);return 1;}
static void run(unsigned n,unsigned error,int restart,int low){
 Engine e={0};Control *c=&e.ep.g.a.board.ctl;
 e.ep.owned=c->configured=c->dev.rec=1;
 Audio *q=&c->dev.q;
 unsigned start=low?512:1088;
 q->ic=start;q->stamp=start<<16;
 slot=n%28;base=n*64;epoch=1;c->epoch[0]=epoch;
 acks=count=0;fail=error;
 Feed f={.engine=&e,.slot=slot,.lock=guard,.unlock=guard,.ack=ack,.read24=read24};
 int r=feed_bound(&f,epoch,1);
 if(!low&&r==0){
   assert(!active&&!acks&&!f.blocks&&q->ic==start&&q->partial==slot+1);
   if(restart)c->epoch[0]++;
   r=feed_bound(&f,epoch,1);
 }
 assert(!active);
 if(error||restart){assert(r<0&&!acks&&!f.blocks&&q->ic==start);return;}
 assert(r==1&&acks==1&&q->ic==start+32&&!q->partial&&q->split_blocks==!low);
 for(unsigned i=0;i<64;i++)assert((uint16_t)q->in[start+i/2][i%2]==(uint16_t)((base+i)*31337u));
}
int main(void){
 for(unsigned n=0;n<1024;n++){run(n,0,0,0);run(n,0,0,1);}
 for(unsigned k=1;k<=45;k++)run(k,k,0,0);
 run(27,0,1,0);
 puts("Split and recovery paths: all PCM16 values, 45 failed exchanges, epoch change passed");
}
