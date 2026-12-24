#include "runtime.c"
#include "boot_region.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static int start_region(Region *r,uint32_t *h,uintptr_t sp){
 return can_observe(h,sp)&&finish_region(r,h,sp,fingerprint_region(r));
}
static void verify_usb_marker(void){
 const uint8_t stock[]={0x12,0x01,0x00,0x02,0xef,0x02,0x01,0x40,0x35,0x12,
                        0x39,0x01,0x00,0x02,0x01,0x02,0x03,0x01};
 uint8_t descriptor[sizeof stock];
 for(unsigned i=0;i<sizeof stock;i++){
   memcpy(descriptor,stock,sizeof stock);
   descriptor[i]^=1;
   assert(!mark_usb_revision(descriptor)&&descriptor[i]==(stock[i]^1));
 }
 memcpy(descriptor,stock,sizeof stock);
 assert(mark_usb_revision(descriptor));
 for(unsigned i=0;i<sizeof stock;i++)assert(descriptor[i]==(i==12?0x16:stock[i]));
 assert(!mark_usb_revision(descriptor));
 puts("USB revision marker changes only bcdDevice and rejects mismatched descriptors");
}
int main(void){
 verify_usb_marker();
 assert(region_reason(0,0)==START_UNKNOWN);
 assert(region_reason(3,0)==START_CHANGED);
 assert(region_reason(REGION_ADDR,0)==START_GUARD);
 assert(region_reason(REGION_ADDR,1)==START_OK);
 assert(region_reason(0x12345678,0)==START_LATCH);
 Region r;
 memset(&r,0xaa,sizeof r);
 uint32_t h[]={0x20006a58,0x20044e58,0x20006a58};
 const uintptr_t sp=REGION_ADDR-16;
 assert(can_observe(h,sp));
 assert(!can_observe(h,0x20050000));
 uint32_t hash=fingerprint_region(&r);
 ((unsigned char*)&r)[703]^=1;
 Region changed=r;
 assert(!finish_region(&r,h,sp,hash)&&!memcmp(&changed,&r,sizeof r));
 h[2]+=128;
 assert(finish_region(&r,h,sp,fingerprint_region(&r)));
 h[2]=h[0];
 assert(checked_region(&r,h)==&r.state);
 for(unsigned i=sizeof r.state.head_guard;i<sizeof r.state;i++)assert(!((unsigned char*)&r.state)[i]);
 r.state.head_guard^=1;assert(!checked_region(&r,h));r.state.head_guard^=1;
 r.end_b^=1;assert(!checked_region(&r,h));
 assert(start_region(&r,h,sp));
 Region before=r;
 h[2]+=4;
 assert(!start_region(&r,h,sp)&&!memcmp(&r,&before,sizeof r));
 h[2]-=4;
 assert(!start_region(&r,h,MIN_MSP-4)&&!start_region(&r,h,REGION_END));
 assert(!memcmp(&r,&before,sizeof r));
 h[1]+=32;
 assert(!start_region(&r,h,sp));
 puts("Boot guard and heap boundary checks passed on simulated memory");
}
