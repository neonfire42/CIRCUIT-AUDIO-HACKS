#include "dma_gate.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 Snapshot good={.cr1=0x47,.cr2=0x1703,.sr=2,.exclusive=1,.clocked=1,
   .rx_free=1,.tx_free=1,.cache_ready=1,.slot_owned=1,.main_dsp=1};
 assert(can_reserve(&good));
 for(unsigned i=0;i<=2;i++)for(unsigned j=0;j<=2;j++){
    volatile uint8_t a=i,b=j;
    int ok=reserve_pair(&good,&a,&b);
    assert(ok==(i==1&&j==1));
    assert(ok?(!a&&!b):(a==i&&b==j));
 }
 #define DENY(field,val) do { Snapshot bad=good;bad.field=val;assert(!can_reserve(&bad)); }while(0)
 DENY(rx_cr,1);DENY(tx_cr,1);DENY(clocked,0);DENY(rx_left,1);DENY(tx_left,1);
 DENY(exclusive,0);DENY(cr2,0x1700);DENY(sr,128);DENY(sr,1);DENY(suspended,1);
 DENY(slot_owned,0);DENY(cache_ready,0);DENY(main_dsp,0);
 puts("DMA admission, partial reservation rollback and 13 refusal cases passed");
}
