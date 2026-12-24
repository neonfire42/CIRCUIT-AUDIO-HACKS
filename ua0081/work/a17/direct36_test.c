#define main progress_sanity
#include "progress_test.c"
#undef main
#include <stdio.h>
static unsigned step,fail,delay,fault,pause_count;
static uint32_t status36(void){
 if(step==fail)return fault;
 if(pause_count){pause_count--;return 0;}
 unsigned phase=step%6;
 return DSP_SPI_TXE|((phase!=0)?DSP_SPI_RXNE:0);
}
static void send36(uint8_t byte){
 unsigned phase=step%6;
 assert(phase==0||phase==1||phase==3);
 assert(byte==(phase?0:0x40));
 step++;pause_count=delay;
}
static uint8_t get36(void){
 unsigned phase=step%6;
 assert(phase==2||phase==4||phase==5);
 uint8_t byte=(step/6)*3+(phase==2?0:phase-3);
 step++;pause_count=delay;
 return byte;
}
#define AUDIO_DIRECT36
#define SHORT_MODEL
#define SHORT_STATUS() status36()
#define SHORT_SEND(v) send36(v)
#define SHORT_GET() get36()
#include "short_reply.h"
static void run36(unsigned stop,unsigned flag,unsigned expected,unsigned lag){
 CaptureTiming t={0};
 CaptureSpi bus={.timing=&t,.period=120000};
 bus.poll.cycle_limit=15000;
 step=reads=ready=0;fail=stop;fault=flag;pause_count=delay=lag;
 uint8_t data[131]={0};
 int ok=direct36(&bus,data+1);
 assert(ok==!expected&&t.fault==expected&&step==stop);
 assert(!data[0]&&!data[130]);
 if(ok)for(unsigned i=0;i<129;i++)assert(data[i+1]==i);
}
int main(void){
 for(unsigned lag=0;lag<8;lag++)run36(258,0,0,lag);
 for(unsigned i=0;i<258;i++){
   run36(i,0,TIMING_SPI_DEADLINE,0);
   run36(i,DSP_SPI_OVR,TIMING_SPI_OVERRUN,0);
   run36(i,DSP_SPI_FRE,TIMING_SPI_FRAME_ERROR,0);
   run36(i,DSP_SPI_MODF,TIMING_SPI_MODE_FAULT,0);
   if(i%6==0)run36(i,DSP_SPI_RXNE,TIMING_SPI_UNEXPECTED,0);
 }
 puts("A36 full payload, byte sequence and 1075 fault cases passed");
 return 0;
}
