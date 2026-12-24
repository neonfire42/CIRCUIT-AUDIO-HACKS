#define AUDIO_PACE30
#define AUDIO_LEAN
#define AUDIO_QUEUE_FRAMES 1152
#define AUDIO_PRIME_FRAMES 1088
#define AUDIO_LOW_WATERMARK 1056
#define AUDIO_HIGH_WATERMARK 1120
#include "../a16/tracks_duplex.c"
#include "pace30.h"
#include <assert.h>
int main(void){
 Audio q={0};
#ifdef AUDIO_YIELD32
 q.ic=1088;after_optional32(&q);
 assert(defer_extra(&q)&&!defer_extra(&q));
 after_optional32(&q);q.ic-=48;
 assert(!defer_extra(&q));
#endif
 for(unsigned f=0;f<=1153;f++){
#ifdef AUDIO_PRIORITY33
   q.ic=f;q.empty_hint=0;
   assert(defer33(&q,1)==(f>=1056&&f<=1152));
#ifdef AUDIO_MARGIN35
   assert(defer33(&q,0)==(f>=1104&&f<=1152));
#elif defined(AUDIO_RESERVE34)
   assert(defer33(&q,0)==(f>=1088&&f<=1152));
#else
   assert(defer33(&q,0)==(f>1120&&f<=1152));
#endif
#endif
   q.ic=f;q.empty_hint=1;
   assert(defer_extra(&q)==(f>=1056&&f<=1152));
   assert(defer_extra(&q)==(f>1120&&f<=1152));
   for(unsigned b=0;b<64;b++)assert(sample_overrun(b,f)==(f<1056||b%8==0));
 }
 q=(Audio){0};
 int16_t pcm[64]={0};uint8_t pkt[196];
 while(q.ic<1088)assert(capture(&q,pcm));
 for(unsigned i=0;i<60000;i++){
   unsigned n=transmit(&q,pkt,196);assert(n==192);
   unsigned available=1+i%2;
   for(unsigned j=0;j<4;j++){
#ifdef AUDIO_PRIORITY33
     if(j<3&&defer33(&q,j==2))continue;
#else
     if(j<3&&defer_extra(&q))continue;
#endif
     if(!available){q.empty_hint=1;continue;}
     q.empty_hint=0;assert(capture(&q,pcm));available--;
#ifdef AUDIO_YIELD32
     if(j<3)after_optional32(&q);
#endif
   }
   assert(!available&&!q.missing_frames&&!q.fault);
 }
 assert(q.deferred>0);
 return 0;
}
