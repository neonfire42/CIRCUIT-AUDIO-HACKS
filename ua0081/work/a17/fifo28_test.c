#define main progress_sanity
#include "progress_test.c"
#undef main
static unsigned sent_count,got,step,delay,inject,failbit,stall;
static unsigned separate;
static uint32_t status(void){
 if(step==inject)return failbit;
 if(step==stall)return 0;
 if(delay){delay--;return 0;}
 if(separate&&sent_count>got)return DSP_SPI_RXNE;
 return DSP_SPI_TXE|(sent_count>got?DSP_SPI_RXNE:0);
}
static void send_byte(uint8_t b){
 assert(sent_count<129&&sent_count-got<2);
 assert(b==(sent_count%3?0:0x40));sent_count++;if(separate||sent_count==1)step++;
}
static uint8_t receive_byte(void){
 assert(got<sent_count);step++;return 0x31+got++;
}
#define SHORT_MODEL
#define SHORT_STATUS() status()
#define SHORT_SEND(v) send_byte(v)
#define SHORT_GET() receive_byte()
#include "fifo28.h"
int main(void){
 for(separate=0;separate<2;separate++){
 unsigned n=separate?258:130;
 for(unsigned i=0;i<=2*n;i++){
  CaptureTiming t={0};CaptureSpi bus={.timing=&t,.period=120000};
  bus.poll.cycle_limit=15000;
  sent_count=got=step=reads=ready=0;delay=3;failbit=DSP_SPI_OVR;
  inject=i<n?i:999;stall=i>=n?i-n:999;
  uint8_t out[129];
  int ok=fifo28(&bus,out);
  assert(ok==(i==2*n));
  if(ok){assert(got==129&&sent_count==129);for(int j=0;j<129;j++)assert(out[j]==49+j);}
  else assert(t.fault);
 }
 }
}
