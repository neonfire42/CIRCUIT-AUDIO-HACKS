#define A17_CAPTURE_TARGET
#include "../a16/runtime.c"
#include "health_status.h"
#include <assert.h>

static uint32_t read_metric(const uint8_t *reply,unsigned index){
 uint32_t value=0;
 for(unsigned i=0;i<5;i++)value|=(uint32_t)reply[8+5*index+i]<<(7*i);
 return value;
}

int main(void){
 uint8_t reply[34];
 assert(capture_health_status(0,reply)==sizeof reply);
 assert(reply[0]==240&&reply[4]==86&&reply[5]==1&&reply[6]==127&&reply[33]==247);
 State s={0};
 s.w.phase=STREAM;
 s.w.probe=DSP_PROBE_DONE;
 s.w.feed.ring_full_sessions=1;
 s.w.checkpoint_attempts=30000;
 s.w.checkpoint_blocks=25000;
 s.w.checkpoint_busy=UINT32_MAX;
 assert(capture_health_status(&s,reply)==sizeof reply);
 assert(reply[6]==STREAM&&reply[7]==DSP_PROBE_DONE);
 assert(read_metric(reply,0)==1&&read_metric(reply,1)==30000);
 assert(read_metric(reply,2)==25000&&read_metric(reply,3)==UINT32_MAX);
 assert(read_metric(reply,4)==0);
 for(unsigned i=1;i<33;i++)assert(reply[i]<128);
}
