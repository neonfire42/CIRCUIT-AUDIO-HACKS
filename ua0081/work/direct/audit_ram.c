#include "runtime.c"
#include "boot_region.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
int main(void){
 uint32_t h[]={0x20006a58,0x20044e58,0x20006a58};
 Region r;memset(&r,0,sizeof r);
 assert(can_observe(h,0x2004fff0));
 assert(finish_region(&r,h,0x2004fff0,fingerprint_region(&r)));
 unsigned missed=0;
 volatile unsigned char *p=(volatile unsigned char *)&r.state;
 for(unsigned k=0;k<sizeof r.state;k++){
 p[k]^=1;
 if(checked_region(&r,h))missed++;
 p[k]^=1;
 }
 printf("Host State %zu bytes, mutations undetected %u\n",sizeof r.state,missed);
 assert(missed==sizeof r.state-4);
}
