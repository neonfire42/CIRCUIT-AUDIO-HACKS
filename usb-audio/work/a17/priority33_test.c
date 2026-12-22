#define AUDIO_PRIORITY33
#define AUDIO_YIELD32
#define main steady_test
#include "pace30_test.c"
#undef main
#include <stdio.h>
int main(void){
 for(unsigned gap=1;gap<=16;gap++){
   Audio q={0};int16_t pcm[64]={0};uint8_t packet[196];
   while(q.ic<1088)assert(capture(&q,pcm));
   unsigned pending=0,peak=0,checks=0;
   for(unsigned ms=0;ms<60000;ms++){
     assert(transmit(&q,packet,196));
     pending+=1+ms%2;
     if(pending>peak)peak=pending;
     assert(pending<=28);
     if(ms%200<gap)continue;
     for(unsigned j=0;j<4;j++){
       if(j<3&&defer33(&q,j==2))continue;
       if(j<3)checks++;
       if(!pending){q.empty_hint=1;continue;}
       if(q.ic>1120)continue;
       q.empty_hint=0;assert(capture(&q,pcm));pending--;
       if(j<3)after_optional32(&q);
     }
     assert(!q.fault&&!q.missing_frames);
   }
   assert(!pending);
   printf("%u optional checks, ",checks);
   printf("%u ms gap, peak %u blocks, %u pending at end\n",gap,peak,pending);
 }
}
