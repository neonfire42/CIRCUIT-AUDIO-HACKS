#include "runtime.c"
#include <assert.h>
#include <stdio.h>
static unsigned count,held,conflict;
static void lock(void *ctx){assert(ctx&&!held);held=1;}
static void unlock(void *ctx){assert(ctx&&held);held=0;}
static int read_word(void *ctx,unsigned addr,uint32_t *v){
 assert(!held&&ctx);
 unsigned expected=count<544?0x3d80+count%272:count==544?RUN_ADDR:IDLE_ADDR;
 assert(count<546&&addr==expected);
 *v=++count==conflict;
 return 1;
}
int main(void){
 State s={0};Worker *w=&s.w;
 w->feed=(Feed){.engine=&s.e,.ctx=&s,.lock=lock,.unlock=unlock,.read24=read_word};
 w->epoch=0xffffffffu;
 for(unsigned i=0;i<1000;i++)assert(!poll_due(w,0xffffffffu));
 assert(poll_due(w,0)&&!poll_due(w,0));
 assert(!probe_capture(w)&&!count);
 s.e.ep.owned=1;
 Control *c=&s.e.ep.g.a.board.ctl;c->configured=c->dev.rec=1;
 for(conflict=1;conflict<=547;conflict++){
   w->phase=BOOT;w->probe=0;count=0;
   for(int i=0;i<67;i++)assert(!probe_capture(w));
   assert(probe_capture(w)==(conflict==547));
   if(conflict<=546)assert(w->phase==STOPPED&&w->probe==127&&count==conflict);
 }
 puts("DSP preflight blocked every single-word conflict in two scans and the final command check");
}
