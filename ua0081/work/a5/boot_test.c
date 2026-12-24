#include "runtime.c"
#include "boot_region.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static int start_region(Region *r,uint32_t *h,uintptr_t sp){
 return can_observe(h,sp)&&finish_region(r,h,sp,fingerprint_region(r));
}
int main(void){
 assert(region_reason(0,0)==START_UNKNOWN);
 assert(region_reason(3,0)==START_CHANGED);
 assert(region_reason(REGION_ADDR,0)==START_GUARD);
 assert(region_reason(REGION_ADDR,1)==START_OK);
 assert(region_reason(0x12345678,0)==START_LATCH);
 Region r;
 memset(&r,0xaa,sizeof r);
 uint32_t h[]={0x20006a58,0x20044e58,0x20006a58};
 assert(can_observe(h,0x2004fff0));
 uint32_t hash=fingerprint_region(&r);
 ((unsigned char*)&r)[703]^=1;
 Region changed=r;
 assert(!finish_region(&r,h,0x2004fff0,hash)&&!memcmp(&changed,&r,sizeof r));
 h[2]+=128;
 assert(finish_region(&r,h,0x2004fff0,fingerprint_region(&r)));
 h[2]=h[0];
 assert(checked_region(&r,h)==&r.state);
 for(unsigned i=sizeof r.state.head_guard;i<sizeof r.state;i++)assert(!((unsigned char*)&r.state)[i]);
 r.state.head_guard^=1;assert(!checked_region(&r,h));r.state.head_guard^=1;
 r.end_b^=1;assert(!checked_region(&r,h));
 assert(start_region(&r,h,0x2004fff0));
 Region before=r;
 h[2]+=4;
 assert(!start_region(&r,h,0x2004fff0)&&!memcmp(&r,&before,sizeof r));
 h[2]-=4;
 assert(!start_region(&r,h,REGION_END));
 assert(!memcmp(&r,&before,sizeof r));
 h[1]+=32;
 assert(!start_region(&r,h,0x2004fff0));
 puts("Boot guard and heap boundary checks passed on simulated memory");
}
