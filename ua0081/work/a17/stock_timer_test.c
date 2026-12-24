#include <stdint.h>
#include <assert.h>
#include "stock_timer.h"

int main(void){
 assert(timer_forward(600,500,1000)==100);
 assert(timer_forward(10,990,1000)==20);
 assert(capture_tick_delta((CaptureTick){10,900},(CaptureTick){10,400},1000)==500);
 assert(capture_tick_delta((CaptureTick){10,100},(CaptureTick){11,900},1000)==200);
 assert(capture_tick_delta((CaptureTick){UINT32_MAX,100},(CaptureTick){0,900},1000)==200);
 assert(capture_tick_delta((CaptureTick){10,100},(CaptureTick){10,900},1000)==0);
 assert(capture_tick_delta((CaptureTick){10,UINT32_MAX},(CaptureTick){11,900},1000)==0);
 assert(capture_tick_delta((CaptureTick){10,100},(CaptureTick){20,100},1000)==0);
}
