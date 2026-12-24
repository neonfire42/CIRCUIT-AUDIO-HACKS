#include "runtime.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 State s={0};
 Control *c=&s.e.ep.g.a.board.ctl;
 Device *d=&c->dev;
 uint8_t data[196]={0};
 d->ports.in=130;
 assert(!request_reference(&s));
 s.advertised=s.e.ep.owned=c->configured=1;
 assert(!request_reference(&s));
 set_alt(d,3,1);
 for(unsigned i=0;i<8;i++){
    d->tone_ms=1u<<i;assert(!next_in(c,130,0,data,196));
 }
 d->tone_ms=0;
 assert(request_reference(&s)&&!request_reference(&s));
 assert(!next_in(c,130,1,data,196)&&d->tone_ms==250);
 int prior[2]={0},cross[2]={0};
 for(int ms=0;ms<250;ms++){
  assert(next_in(c,130,0,data,196)==192);
  for(int i=0;i<192;i+=2){
   int ch=(i>>1)&1;
   int v=(int16_t)(data[i]+256*data[i+1]);
   assert(v>=-512&&v<=512);
   if(v>0&&prior[ch]<=0)cross[ch]++;
   prior[ch]=v;
  }
 }
 assert(cross[0]==250&&cross[1]==500&&!d->tone_ms);
 assert(next_in(c,130,0,data,196)==192);
 for(int i=0;i<192;i++)assert(data[i]==0);
 int16_t samples[64]={123,321};
 for(int n=0;n<4;n++)assert(record32(d,samples));
 assert(next_in(c,130,0,data,196)==192&&data[0]==123&&data[2]==65&&data[3]==1);
 assert(request_reference(&s));
 set_alt(d,3,0);assert(!d->tone_ms);
 puts("12000 frames, 1/2 kHz stereo, automatic return and stream close passed");
}
