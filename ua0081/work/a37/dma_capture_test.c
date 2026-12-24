#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "dma_capture.h"
int main(void){
 DmaCapture d={0};uint8_t src[129]={0};
 for(unsigned i=0;i<32;i++)assert(decide_dma(&d,src,1,1)==1&&!d.matched);
 for(unsigned i=0;i<128;i++)src[i]=d.rx[i]=i;
 for(unsigned i=0;i<16;i++)assert(need_reference(&d)&&decide_dma(&d,src,1,1)==1);
 assert(!need_reference(&d));
 for(unsigned i=0;i<111;i++)assert(decide_dma(&d,src,0,1)==1);
 assert(need_reference(&d));d.rx[80]^=1;
 assert(decide_dma(&d,src,1,1)==1&&d.reason==DMA_MISMATCH&&src[80]==80&&d.first_diff==80&&d.diff_count==1);
 d.reason=0;d.rx[128]=1;assert(!decide_dma(&d,src,0,1)&&d.reason==DMA_FRAME);
 assert(!decide_dma(&d,src,0,2)&&d.reason==DMA_LATE);
 assert(decide_dma(&d,src,1,-1)==-1&&d.reason==DMA_UNRETIRED);
 DmaCapture padding_only={0}, shifted={0};
 for(unsigned i=0;i<128;i++){
   src[i]=i;
   padding_only.rx[i]=i;
   shifted.rx[i+1]=i;
 }
 padding_only.rx[128]=0x55;
 assert(decide_dma(&padding_only,src,1,1)==1);
 assert(padding_only.reason==DMA_FRAME&&padding_only.first_diff==128);
 assert(padding_only.diff_count==1&&padding_only.reply_detail==0x55000055u);
 assert(!padding_only.used&&!padding_only.matched);
 assert(decide_dma(&shifted,src,1,1)==1);
 assert(shifted.reason==DMA_FRAME&&shifted.first_diff==1);
 assert(shifted.diff_count==128&&((shifted.shift_matches>>8)&255)==122);
 assert(src[1]==1&&src[127]==127&&src[128]==0);
 puts("DMA qualification, fallback, padding-only and shifted-payload checks passed");
}
