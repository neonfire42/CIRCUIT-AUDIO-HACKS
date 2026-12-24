#include "../a16/service.c"
#include "checkpoint_route.h"
#include <assert.h>

static int abort_read(void *context,unsigned address,uint32_t *value){
 (void)address;
 (void)value;
 volatile uint8_t *semaphore=context;
 assert(semaphore[0]==0);
 return 0;
}
static void reject_stop(void);
static int stop_command(void *context,unsigned address,unsigned value){
 (void)context;
 (void)address;
 (void)value;
 reject_stop();
 return 0;
}
static void reject_stop(void){assert(!"SPI fault must not trigger a stock write");}
static void lock_usb(void *context){(void)context;}

int main(void){
 volatile uint8_t semaphore[2]={1,1};
 Engine engine={.ep={.owned=1}};
 engine.ep.g.a.board.ctl.configured=1;
 engine.ep.g.a.board.ctl.dev.rec=1;
 Worker worker={.phase=STREAM,.probe=68,.command=stop_command,
     .timing={.mode=TIMING_SPI,.fault=TIMING_EXCHANGE},
     .feed={.engine=&engine,.ctx=(void*)semaphore,.read24=abort_read,
            .lock=lock_usb,.unlock=lock_usb}};
 assert(capture_at_task_boundary(&worker,semaphore,0)==CAPTURE_CHECKPOINT_SKIPPED&&semaphore[0]==1);
 semaphore[0]=0;
 assert(capture_at_task_boundary(&worker,semaphore,1)==CAPTURE_CHECKPOINT_BUSY&&semaphore[0]==0);
 semaphore[0]=2;
 assert(capture_at_task_boundary(&worker,semaphore,1)==CAPTURE_CHECKPOINT_BUSY&&semaphore[0]==2);
 semaphore[0]=1;
 assert(capture_at_task_boundary(&worker,semaphore,1)==-1&&semaphore[0]==1);
 assert(worker.phase==STOPPED&&worker.late==1);
}
