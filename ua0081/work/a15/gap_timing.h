/* Cycle-count probes for the source-only scheduling prototype. The target
   can use the DWT counter that the stock main loop already reads. */
typedef uint32_t (*ReadCycles)(void);
typedef void (*StockLockAcquire)(volatile uint8_t*);

typedef struct {
 uint32_t longest_callback, longest_lock_wait, longest_capture;
 uint32_t completed_blocks, shortest_block, longest_block, busy_turns;
 uint64_t completed_block_cycles;
} GapTiming;

static inline void gap_maximum(uint32_t *maximum,uint32_t elapsed){
 if(elapsed>*maximum)*maximum=elapsed;
}

static inline void timed_stock_lock(volatile uint8_t *semaphore,StockLockAcquire acquire,
                                    ReadCycles cycles,GapTiming *timing){
 uint32_t start=cycles();
 acquire(semaphore);
 gap_maximum(&timing->longest_lock_wait,cycles()-start);
}

/* Empty polls and failed transfers must not improve the completed-block
   average. Use cycle counts so a 500 us transaction stays distinguishable
   from a 900 us one in the same millisecond tick. */
static inline int timed_feed_block(Feed *feed,unsigned epoch,ReadCycles cycles,GapTiming *timing){
 uint32_t start=cycles();
 int result=feed_bound(feed,epoch,1);
 if(result==1){
   uint32_t elapsed=cycles()-start;
   if(!timing->completed_blocks||elapsed<timing->shortest_block)
      timing->shortest_block=elapsed;
   gap_maximum(&timing->longest_block,elapsed);
   timing->completed_block_cycles+=elapsed;
   timing->completed_blocks++;
 }
 return result;
}
