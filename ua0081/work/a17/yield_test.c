#define AUDIO_YIELD
#define AUDIO_LEAN
#define AUDIO_QUEUE_FRAMES 1152
#define AUDIO_PRIME_FRAMES 1088
#define AUDIO_LOW_WATERMARK 1056
#define AUDIO_HIGH_WATERMARK 1120
#define A17_DSP_CAPTURE_REPLAY
#include "../a16/service.c"
#include <assert.h>
static void guard(void *c){(void)c;}
static int read24(void *c,unsigned addr,uint32_t *value){
 (void)c;*value=wide_ready_address(addr);return 1;
}
static int ack(void *c,unsigned addr){(void)c;return wide_ready_address(addr);}
int main(void){
 for(unsigned start=0;start<=1152;start+=32){
  Engine e={.ep={.owned=1}};
  Control *c=&e.ep.g.a.board.ctl;
  c->configured=c->dev.rec=1;
  c->dev.q.ic=start;c->dev.q.stamp=start<<16;
  Worker w={.phase=STREAM,.feed={.engine=&e,.lock=guard,.unlock=guard,.read24=read24,.ack=ack}};
#ifdef AUDIO_YIELD32
  int expected=start==1152?0:start>=992?1:2;
#else
  int expected=start==1152?0:start>=1024?1:2;
#endif
  assert(service(&w)==expected);
  assert(c->dev.q.ic==start+32*expected);
 }
}
