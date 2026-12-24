#include "service.c"
#include "gap_queue.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t semaphore[2]={1,1};
static unsigned reads,acks,stops,locked;
static unsigned events,pops,empty;
static uint32_t clock_value;
static uint32_t cycles(void){return clock_value;}
static void acquire(volatile uint8_t *gate){assert(*gate==1);*gate=0;clock_value+=937;}
static void enter(void *ctx){assert(ctx&&!locked);locked=1;}
static void leave(void *ctx){assert(ctx&&locked);locked=0;}
static int read_word(void *ctx,unsigned address,uint32_t *value){
 assert(ctx&&!locked&&semaphore[0]==0);
 reads++;
 clock_value+=events==3?17:11;
 if(address>=0x3d83&&address<=0x3d86)*value=!empty;
 else if(address==0x3d82|| (address>=0x3d90&&address<=0x3e8f))*value=0;
 else return 0;
 return 1;
}
static int ack(void *ctx,unsigned address){
 assert(ctx&&!locked&&semaphore[0]==0&&address==0x3d83+acks%4);
 acks++;return 1;
}
static int command(void *ctx,unsigned address,unsigned value){
 assert(ctx&&!locked&&semaphore[0]==0&&address==RUN_ADDR&&!value);
 stops++;return 1;
}
static void callback(void *payload){
 assert(pops==events+1&&*(const uint8_t*)payload==events);
 if(events==0)assert(acks==0);
 if(events==1)assert(acks==1);
 if(events==2)assert(acks==1);
 /* Simulate a separate stock worker holding the DSP lock after callback 2. */
 semaphore[0]=events==1?0:1;
 clock_value+=events==1?391:134;
 events++;
}
static int pop_event(void *context,StockCallbackMessage *message){
 assert(context&&message->length>=sizeof(StockCallback)+1);
 if(pops==3)return 0;
 StockCallback target=callback;
 memcpy(message->bytes,&target,sizeof target);
 message->bytes[sizeof target]=(uint8_t)pops++;
 message->length=sizeof target+1;
 return 1;
}
static void move_bytes(void *dst,const void *src,size_t size){
 memmove(dst,src,size);
}
int main(void){
 Engine e={0};
 Board *b=&e.ep.g.a.board;
 e.ep.owned=1;
 b->ctl.configured=b->ctl.dev.rec=1;
 Worker w={.phase=STREAM,.probe=68,.command=command,
     .feed={.engine=&e,.ctx=b,.read24=read_word,.ack=ack,.lock=enter,.unlock=leave}};
 semaphore[0]=0;
 assert(!capture_checkpoint(&w,semaphore,NULL,NULL)&&!reads&&!acks&&!semaphore[0]);
 semaphore[0]=1;
 w.probe=67;
 assert(!capture_checkpoint(&w,semaphore,NULL,NULL)&&!reads&&!acks&&semaphore[0]==1);
 w.probe=68;
 assert(capture_checkpoint(&w,semaphore,NULL,NULL)==1);
 assert(reads==45&&acks==1&&!stops&&w.feed.blocks==1&&b->ctl.dev.q.ic==32&&semaphore[0]==1);
 b->ctl.epoch[0]++;
 assert(capture_checkpoint(&w,semaphore,NULL,NULL)==-1);
 assert(reads==45&&acks==1&&stops==1&&semaphore[0]==1&&w.phase==WAIT_IDLE);
 uint8_t scratch[64];
 StockCallbackQueue queue={.fifo=&queue,.scratch=scratch,.scratch_bytes=sizeof scratch};
 w.phase=STREAM;w.epoch=b->ctl.epoch[0];w.feed.slot=w.feed.halt=0;
 reads=acks=stops=0;
 GapTiming timing={0};
 clock_value=UINT32_MAX-5;
 drain_with_capture(&queue,pop_event,move_bytes,&w,semaphore,cycles,&timing);
 assert(events==3&&acks==2&&reads==90&&!stops&&semaphore[0]==1);
 timed_stock_lock(semaphore,acquire,cycles,&timing);
 assert(semaphore[0]==0&&timing.longest_callback==391&&timing.longest_capture==765&&timing.longest_lock_wait==937);
 empty=1;
 assert(timed_feed_block(&w.feed,w.epoch,cycles,&timing)==0);
 assert(timing.completed_blocks==2&&timing.shortest_block==495&&timing.longest_block==765&&
        timing.completed_block_cycles==1260&&timing.busy_turns==1);
 puts("Stock callbacks kept their order and payloads with capture between them and no wait on a busy DSP lock");
}
