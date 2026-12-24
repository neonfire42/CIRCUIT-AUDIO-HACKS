#include <stdint.h>
#include <assert.h>
#include <stdio.h>
enum {PCM_BASE=0x3e14};
typedef struct {unsigned burst_state,burst_blocks,sent_blocks;struct {unsigned timing;}w;} State;
typedef struct {State *ctx;} StockStream;
typedef struct {int a,b;} DspSpiMmio; typedef struct {DspSpiMmio mmio;unsigned period;struct {unsigned cycle_limit;}poll;unsigned *timing;} CaptureSpi;
static uint16_t cache;
#define DSP_WRITE_ADDRESS_4486 (&cache)
#define SPI2_4486 1
#define DWT_CYCLES_4486 2
#define CAPTURE_SYSTICK_RELOAD 215999
#define SPI_STOCK_GPIO(x) assert((x)==0x080291b9u)
static unsigned memory[43],idx,corrupt,fail;
static int spi_capture_begin(CaptureSpi *b){return !!b;}
static int spi_capture_end(CaptureSpi *b){return !!b;}
static int capture_spi2_idle(void){return 1;}
static int spi_capture_exchange(CaptureSpi *b,uint8_t *c,uint8_t *r){
 assert(b&&r&&!c[0]&&c[1]*256+c[2]==PCM_BASE);idx=0;return 1;
}
static int pb_exchange(CaptureSpi *b,const uint8_t *p,uint8_t *r){
 assert(b&&r&&idx<43);memory[idx++]=p[0]*65536+p[1]*256+p[2];return idx!=fail;
}
static int spi_read4486(unsigned *t,unsigned a,uint32_t *v){
 assert(t&&a>=PCM_BASE&&a<PCM_BASE+43);*v=memory[a-PCM_BASE]^(corrupt==a);return 1;
}
#include "burst_write.h"
int main(void){
 State s={0};StockStream w={&s};uint8_t pcm[64][3]={0};
 for(int i=0;i<64;i++){pcm[i][1]=i*2;pcm[i][2]=i*2+1;}
 for(unsigned f=1;f<=43;f++){
   fail=f;assert(pb_payload(&w,pcm)==-1&&!s.burst_state);
 }
 fail=0;
 for(unsigned i=0;i<43;i++){
    corrupt=PCM_BASE+i;s.burst_state=0;assert(!pb_payload(&w,pcm)&&s.burst_state==2);
 }
 corrupt=0;s.burst_state=0;
 for(;s.sent_blocks<4096;s.sent_blocks++)assert(pb_payload(&w,pcm)==1&&idx==43&&s.burst_state==1);
 for(unsigned i=0;i<128;i++)assert((memory[i/3]>>(8*(2-i%3))&255)==i);
 assert(!(memory[42]&255));corrupt=PCM_BASE+42;
 assert(!pb_payload(&w,pcm)&&s.burst_state==2);
 puts("4096 blocks, 43 transfer failures, 43 readback mismatches and periodic fallback passed");
}
