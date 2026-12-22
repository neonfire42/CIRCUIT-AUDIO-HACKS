#define main progress_sanity
#include "progress_test.c"
#undef main
static unsigned sent_count,got,step,delay,inject,failbit,stall;
static uint32_t status(void){
 if(step==inject)return failbit;
 if(step==stall)return 0;
 if(delay){delay--;return 0;}
 return DSP_SPI_TXE|(sent_count>got?DSP_SPI_RXNE:0);
}
static void send_byte(uint8_t b){
 assert(sent_count<3&&sent_count-got<2);
 assert(b==(sent_count?0:0x40));sent_count++;step++;
}
static uint8_t receive_byte(void){
 assert(got<sent_count);step++;return 0x31+got++;
}
#define SHORT_MODEL
#define SHORT_STATUS() status()
#define SHORT_SEND(v) send_byte(v)
#define SHORT_GET() receive_byte()
#ifdef AUDIO_READY31
#include "ready31.h"
#else
#include "short_reply.h"
#endif
#include <stdio.h>
static unsigned run_case(unsigned wait,unsigned fail,unsigned bit,unsigned stop){
 CaptureTiming timing={0};
 CaptureSpi bus={.timing=&timing,.period=120000};
 bus.poll.cycle_limit=15000;
 sent_count=got=step=reads=ready=0;delay=wait;inject=fail;failbit=bit;stall=stop;
 uint8_t tx[]={0x40,0,0},rx[3]={0};
 int ok=short_exchange(&bus,tx,rx);
 if(ok)assert(step==6&&rx[0]==49&&rx[1]==50&&rx[2]==51&&!timing.fault);
 else assert(timing.fault&&step<6);
 return timing.fault;
}
int main(void){
 for(unsigned n=0;n<8;n++)assert(!run_case(n,9,0,9));
 for(unsigned k=0;k<6;k++){
   assert(run_case(0,k,DSP_SPI_OVR,9)==TIMING_SPI_OVERRUN);
   assert(run_case(0,k,DSP_SPI_FRE,9)==TIMING_SPI_FRAME_ERROR);
   assert(run_case(0,k,DSP_SPI_MODF,9)==TIMING_SPI_MODE_FAULT);
   assert(run_case(0,9,0,k)==TIMING_SPI_DEADLINE);
 }
 assert(run_case(0,0,DSP_SPI_RXNE,9)==TIMING_SPI_UNEXPECTED);
 puts("A26 ordering, delayed readiness, unexpected RX and all six fault positions passed");
}
