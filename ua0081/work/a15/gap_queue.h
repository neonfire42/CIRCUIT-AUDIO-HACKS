/* Source-only replay of the stock main-loop queue drain at 0x0801cff4.
   The main-loop call site is separate from other callers of the stock drain.
   No capture work runs inside a stock callback or from an interrupt. */
#include <stddef.h>
#include "gap_checkpoint.h"

typedef struct {
 void *fifo;
 uint8_t *scratch;
 uint32_t scratch_bytes;
} StockCallbackQueue;

typedef struct {
 uint16_t length;
 uint8_t *bytes;
} StockCallbackMessage;

typedef int (*StockQueuePop)(void*,StockCallbackMessage*);
typedef void (*StockMemoryMove)(void*,const void*,size_t);
typedef void (*StockCallback)(void*);

#ifdef TARGET_4486
_Static_assert(offsetof(StockCallbackQueue,scratch)==4&&
               offsetof(StockCallbackQueue,scratch_bytes)==8,"stock callback queue layout");
_Static_assert(offsetof(StockCallbackMessage,bytes)==4&&sizeof(StockCallback)==4,
               "stock callback message layout");
#endif

static void drain_with_capture(StockCallbackQueue *queue,StockQueuePop pop,
                              StockMemoryMove move,Worker *worker,
                              volatile uint8_t *semaphore,ReadCycles cycles,
                              GapTiming *timing){
 uint8_t *scratch=queue->scratch;
 for(;;){
   StockCallbackMessage message={.length=(uint16_t)queue->scratch_bytes,.bytes=queue->scratch};
   if(!pop(queue->fifo,&message))return;
   StockCallback callback;
   if(message.length<sizeof callback)continue;
   __builtin_memcpy(&callback,message.bytes,sizeof callback);
   move(scratch,message.bytes+sizeof callback,message.length-sizeof callback);
   uint32_t start=cycles();
   callback(scratch);
   uint32_t after=cycles();
   gap_maximum(&timing->longest_callback,after-start);
   if(capture_checkpoint(worker,semaphore,cycles,timing)>0)
     gap_maximum(&timing->longest_capture,cycles()-after);
 }
}
