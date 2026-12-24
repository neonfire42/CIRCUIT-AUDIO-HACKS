#define A17_DSP_CAPTURE_REPLAY
#include "../a16/feed.c"
#include "probe_windows.h"
#include <assert.h>

static int observe(void *context,unsigned address,uint32_t *value){
 unsigned *visits=context;
 assert(address<0x4000);
 visits[address]++;
 *value=0;
 return 1;
}

static int conflict(void *context,unsigned address,uint32_t *value){
 unsigned rejected=*(unsigned*)context;
 *value=address==rejected;
 return 1;
}

int main(void){
 unsigned visits[0x4000]={0};
 Feed feed={.ctx=visits,.read24=observe};
 for(unsigned pass=0;pass<DSP_PROBE_DONE;pass++)assert(probe_wide_windows(&feed,pass));
 for(unsigned address=0;address<0x4000;address++){
   int covered=(address>=0x3400&&address<0x37f4)||(address>=0x3d80&&address<0x3e90);
   assert(visits[address]==(covered?2u:0u));
   int ready=0;
   for(unsigned slot=0;slot<DSP_CAPTURE_SLOTS;slot++)ready|=address==slot_ready(slot);
   assert(wide_ready_address(address)==ready);
 }
 for(unsigned slot=0;slot<DSP_CAPTURE_SLOTS;slot++){
   unsigned address=slot_ready(slot);
   feed=(Feed){.ctx=&address,.read24=conflict};
   unsigned conflicts=0;
   for(unsigned pass=0;pass<DSP_PROBE_DONE;pass++)conflicts+=!probe_wide_windows(&feed,pass);
   assert(conflicts==2);
 }
}
