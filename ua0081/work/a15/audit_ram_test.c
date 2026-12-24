#include "runtime.c"
#include "boot_region.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
int main(void){
 uint32_t h[]={0x20006a58,0x20044e58,0x20006a58};
 Region r;memset(&r,0,sizeof r);
 assert(can_observe(h,REGION_ADDR-16));
 assert(finish_region(&r,h,REGION_ADDR-16,fingerprint_region(&r)));
 State *s=&r.state;
 s->w.feed.engine=&s->e;
 s->signatures[0]=route_signature(s);s->signatures[1]=~s->signatures[0];
 assert(checked_region(&r,h));
 unsigned caught=0;
 unsigned char *p=(unsigned char*)s;
 for(unsigned k=0;k<sizeof *s;k++){
   p[k]^=1;
   if(!checked_region(&r,h))caught++;
   p[k]^=1;
 }
 printf("Host metadata/guard sweep detected %u of %zu one-byte changes before audio reads\n",caught,sizeof *s);
 assert(caught>=26*sizeof(void*)+84);
 unsigned char *q=(unsigned char*)&s->w.feed.read24;
 for(unsigned i=0;i<sizeof s->w.feed.read24;i++){
   q[i]^=1;assert(!checked_region(&r,h));q[i]^=1;
 }
 Audio initial={0};int16_t samples[64]={0};
 for(unsigned k=0;k<N/32;k++){samples[1]=k;assert(capture(&initial,samples));}
 for(unsigned k=0;k<sizeof initial.in;k++){
   Audio test=initial;
   ((unsigned char*)test.in)[k]^=1;
   uint8_t tmp[196];
   for(unsigned i=0;i<6&&!test.fault;i++){if(test.ic<64)assert(capture(&test,samples));transmit(&test,tmp,sizeof tmp);}
   assert(test.fault);
 }
 puts("Every queued PCM byte fault blocked before output");
}
