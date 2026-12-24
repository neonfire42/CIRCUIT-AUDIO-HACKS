#define AUDIO_GUARDED29
#define AUDIO_BURST_PROBE
#define main yield_check
#include "yield_test.c"
#undef main
static int compare_payload(Feed *f){(void)f;return 1;}
static unsigned starts;
static int command(void *ctx,unsigned address,unsigned value){
 (void)ctx;assert(address==RUN_ADDR&&value==1); starts++;return 1;
}
int main(void){
 for(unsigned i=0;i<4;i++){
  Engine e={.ep={.owned=1}};
  e.ep.g.a.board.ctl.configured=e.ep.g.a.board.ctl.dev.rec=1;
  Worker w={.phase=PAUSED,.command=command,.feed={.engine=&e,.lock=guard,.unlock=guard}};
  w.timing.mode=i==0?TIMING_PENDING:TIMING_SPI;
  w.timing.burst=i; starts=0;
  assert(service(&w)==0);
  if(i<2)assert(starts==1&&w.phase==STREAM);
  else {assert(!starts&&w.phase==PAUSED);assert(service(&w)==0&&!starts);}
  w.phase=PAUSED;w.timing.mode=TIMING_STOCK;starts=0;
  assert(service(&w)==0&&!starts);
 }
}
