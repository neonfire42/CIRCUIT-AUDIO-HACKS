#include "stock_stream.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 Playback p={0};StockStream s={.running=1};
 unsigned e=playback_alt(&p,1);
 uint8_t data[196]={0},buf[64][3],fb[3];
 for(unsigned i=0;i<60000;i++){
   assert(playback_packet(&p,e,2,data,188+4*(i%3)));
   assert(pump_pb(&s,&p)==PB_SILENT);
   assert(playback_feedback(&p,e,131,fb)&&fb[2]==12);
 }
 assert(p.silent_packets==60000&&!p.head&&!p.gap);
 data[191]=1;
 assert(playback_packet(&p,e,2,data,192));data[191]=0;
 for(int i=0;i<5;i++)assert(playback_packet(&p,e,2,data,192));
 assert(playback_pull(&p,buf)==PB_DATA);
 assert(playback_pull(&p,buf)==PB_DATA&&buf[31][1]==1);
 for(int i=0;i<25;i++){
   assert(playback_packet(&p,e,2,data,192));
   playback_pull(&p,buf);playback_pull(&p,buf);
 }
 assert(!p.primed&&!p.gap&&p.head==p.tail&&pump_pb(&s,&p)==PB_SILENT);
 puts("60s silent playback: no SPI calls, nonzero right channel retained, idle resumed");
}
