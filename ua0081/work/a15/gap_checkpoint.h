/* Source-only prototype. Call between stock main-loop callbacks, outside
   interrupts, with the same semaphore used by the stock DSP worker. */
#include "gap_timing.h"

static int capture_checkpoint(Worker *w,volatile uint8_t *semaphore,
                              ReadCycles cycles,GapTiming *timing){
 if(w->phase!=STREAM||w->probe!=68||semaphore[1]!=1)return 0;
 uint8_t available=1;
 if(!__atomic_compare_exchange_n(semaphore,&available,0,1,
       __ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
   if(timing)timing->busy_turns++;
   return 0;
 }

 /* A single acknowledged block gives control back to the stock queue. */
 int result=timing?timed_feed_block(&w->feed,w->epoch,cycles,timing):feed_bound(&w->feed,w->epoch,1);
 if(result<0){
   w->late++;
   stop_producer(w);
 }
 __atomic_store_n(semaphore,1,__ATOMIC_RELEASE);
 return result;
}
