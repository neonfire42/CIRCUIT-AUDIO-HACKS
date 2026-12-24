#include <stdlib.h>
#include "runtime.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 uint8_t p[61]={0};p[60]=99;
 assert(audio_status(0,p)==60&&p[6]==0&&p[7]==127);
 State s={0};
 for(unsigned i=0;i<128;i++)assert(capture_bus_ready(&s,i)==(i==71));
 assert(capture_bus_ready(&s,0x347));
 s.advertised=s.main_loaded=1;s.w.phase=STREAM;
 Board *b=&s.e.ep.g.a.board;
 b->ctl.configured=b->ctl.dev.rec=1;
 s.w.feed.blocks=0xffffffff;b->serial=1234567;s.w.late=2;
 s.w.feed.discarded=100;b->ctl.dev.q.ic=256;
 note_fault(b,DSP_OVERRUN_DURING);
 note_fault(b,DSP_ACK);
 note_fault(b,USB_STOP_TIMEOUT);
 note_fault(b,USB_SUBMIT);
 s.w.max_service_gap_ms=19;s.w.gap_capture_ms=2;s.w.gap_stock_ms=7;
 assert(audio_status(&s,p)==60&&p[5]==7&&p[6]==31&&p[7]==STREAM);
 assert(p[0]==240&&p[4]==83&&p[33]==71&&p[34]==6&&p[35]==0&&p[36]==DSP_OVERRUN_DURING&&p[37]==DSP_OVERRUN_DURING&&
 p[38]==USB_STOP_TIMEOUT&&p[39]==0&&p[44]==19&&p[49]==2&&p[54]==7&&p[59]==247&&p[60]==99);
 uint32_t expected[]={0xffffffff,1234567,2,100,256};
 for(unsigned i=0;i<5;i++){
   uint32_t x=0;
   for(int k=4;k>=0;k--){unsigned v=p[8+5*i+k];assert(v<128);x=(x<<7)|v;}
   assert(x==expected[i]);
 }
 if(getenv("STATUS_BINARY"))return fwrite(p,1,60,stdout)==60?0:1;
 puts("Status encoding OK");
}
