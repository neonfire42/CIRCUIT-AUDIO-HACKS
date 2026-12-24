#define AUDIO_STREAM_BURST
#define AUDIO_BURST_PROBE
#define A17_DSP_CAPTURE_REPLAY
#include "../a16/feed.c"
#include <assert.h>
static int result;
static unsigned reads,acks,checks;
static void guard(void *ctx){(void)ctx;}
static int read24(void *ctx,unsigned addr,uint32_t *v){
 (void)ctx;reads++;*v=addr==slot_ready(0);return 1;
}
static int ack(void *ctx,unsigned addr){
 (void)ctx;assert(addr==slot_ready(0));acks++;return 1;
}
static int stream_payload(Feed *f){
 for(unsigned i=0;i<64;i++)f->pcm[i]=123;
 return result;
}
static int compare_payload(Feed *f){checks++;assert(f->pcm[0]==0);return 1;}
int main(void){
 for(result=-1;result<=1;result++){
   Engine e={0};
   Control *c=&e.ep.g.a.board.ctl;
   e.ep.owned=c->configured=c->dev.rec=1;
   Feed f={.engine=&e,.lock=guard,.unlock=guard,.read24=read24,.ack=ack};
   reads=acks=checks=0;
   int n=feed_bound(&f,0,1);
   if(result<0){
     assert(n<0&&f.halt&&!acks&&!f.slot&&!c->dev.q.ic&&!checks&&reads==1);
   }else{
     assert(n==1&&acks==1&&f.slot==1&&c->dev.q.ic==32);
     assert(reads==(result?2:45)&&checks==!result);
   }
 }
}
