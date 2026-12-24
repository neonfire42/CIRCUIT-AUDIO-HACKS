/* One published slot, protected by the existing DSP lock.
   Caller supplies separate 32-byte-aligned Tx/Rx storage. */
typedef struct {
 uint8_t tx[160],rx[144];
 volatile uint32_t reply_detail, shift_matches;
 volatile uint32_t first_diff,diff_count;
 volatile uint32_t matched,used,fallback,reason,attempts,last_ticks,max_ticks,skipped;
} DmaCapture;
_Static_assert(sizeof(DmaCapture)==352,"DMA allocation");
enum { DMA_MISMATCH=1,DMA_FRAME=2,DMA_LATE=3,DMA_UNRETIRED=4,DMA_CONFIG=5 };
static int need_reference(const DmaCapture *d){
 return d->matched<16 || (d->used&127u)==127u;
}
/* -1 stops capture. 0 requests the ordinary reader. 1 accepts a
   verified DMA payload or the original independent reference. */
static int decide_dma(DmaCapture *d,uint8_t *bytes,int reference,int result){
 if(result<0){d->reason=DMA_UNRETIRED;return -1;}
 if(!result){d->skipped++;return reference;}
 const uint8_t *rx=d->rx;
 if(result==2)d->reason=DMA_LATE;
 else if(reference){
    unsigned changes=0, first=0, differences=0, first_bytes=0;
    unsigned earlier=0,later=0,earlier_word=0,later_word=0;
    for(unsigned i=0;i<129;i++){
       if(bytes[i]!=rx[i]){
          if(!differences){first=i;first_bytes=(bytes[i]<<8)|rx[i];}
          differences++;
       }
       if(i>=2&&i<128&&(i&1))
          changes+=bytes[i]!=bytes[i-2]||bytes[i-1]!=bytes[i-3];
    }
    if(differences||rx[128]){
       for(unsigned i=3;i<125;i++){
          earlier+=bytes[i]==rx[i-1];
          later+=bytes[i]==rx[i+1];
          earlier_word+=bytes[i]==rx[i-3];
          later_word+=bytes[i]==rx[i+3];
       }
       d->first_diff=first;
       d->diff_count=differences;
       d->reply_detail=first_bytes|((uint32_t)bytes[128]<<16)|((uint32_t)rx[128]<<24);
       d->shift_matches=earlier|(later<<8)|(earlier_word<<16)|(later_word<<24);
       d->reason=rx[128]?DMA_FRAME:DMA_MISMATCH;
    }else if(changes>=16)d->matched++;
    else if(d->matched<16)return 1;
 }else if(rx[128]){
    d->reply_detail=(uint32_t)rx[128]<<24;
    d->reason=DMA_FRAME;
 }
 if(d->reason){d->fallback++;return reference;}
 for(unsigned i=0;i<129;i++)bytes[i]=rx[i];
 d->used++;return 1;
}
#ifdef TARGET_4486
#define DMA_REG(a) (*(volatile const uint32_t *)(uintptr_t)(a))
static int dma_handle_ok(uintptr_t h,unsigned stream){
 if((h&3)||h<0x20000000u||h>0x20044e50u)return 0;
 uintptr_t desc=DMA_REG(h);
 if(desc&3)return 0;
 if(!((desc>=0x08010000u&&desc<0x08080000u)||
      (desc>=0x20000000u&&desc<=0x20044e50u)))return 0;
 return DMA_REG(desc)==stream;
}
static void dma_deselect(void){
 SPI_STOCK_GPIO(0x080291cbu);
 SPI_STOCK_GPIO(0x080291a3u);
 *DSP_WRITE_ADDRESS_4486=UINT16_MAX;
}
static int dma_transfer(DmaCapture *d,unsigned slot,void *bus){
 uint32_t mask,exception,priority;
 __asm__ volatile("mrs %0, primask\n mrs %1, ipsr\n mrs %2, basepri":"=r"(mask),"=r"(exception),"=r"(priority));
 if(mask||exception||priority||slot>=DSP_CAPTURE_SLOTS||((uintptr_t)d&31))return 0;
 if((DMA_REG(0xe000ed14u)&(1u<<16))||!(DMA_REG(0x40023840u)&(1u<<14))||
    !capture_spi2_idle())return 0;
 uintptr_t iface=DMA_REG(0x20000320u);
 if((iface&3)||iface<0x20000000u||iface>0x20044e40u)return 0;
 volatile uint8_t *sem=(volatile uint8_t*)iface;
 if(sem[0]!=1||sem[2]!=1)return 0;
 if(!dma_handle_ok(DMA_REG(iface+12),0x40026058u)||
    !dma_handle_ok(DMA_REG(iface+16),0x40026070u)||
    DMA_REG(0x40026060u)!=0x4000380cu||DMA_REG(0x40026078u)!=0x4000380cu||
    (DMA_REG(0x40026058u)&~0x400u)!=0x10014u||DMA_REG(0x40026070u)!=0x10454u||
    DMA_REG(0x4002605cu)||DMA_REG(0x40026074u)||
    DMA_REG(0x40003800u)!=0x347u||DMA_REG(0x40003804u)!=0x1703u){
    d->reason=DMA_CONFIG;return 0;
 }
 unsigned addr=slot_payload(slot);
 uint8_t cmd[3]={128,addr>>8,addr},discard[3];
 if(!d->attempts)for(unsigned i=0;i<129;i+=3){
    d->tx[i]=64;d->tx[i+1]=0;d->tx[i+2]=0;
 }
 d->rx[128]=255;
 uint32_t period=CAPTURE_SYSTICK_RELOAD+1u;
 uint32_t before=CAPTURE_SYSTICK_VALUE;
 __asm__ volatile("cpsid i":::"memory");
 if(sem[0]!=1||sem[2]!=1||!capture_spi2_idle()){
    __asm__ volatile("cpsie i":::"memory");return 0;
 }
 *DSP_WRITE_ADDRESS_4486=UINT16_MAX;
 SPI_STOCK_GPIO(0x08029191u);
 SPI_STOCK_GPIO(0x080291b9u);
 /* Complete the address phase before DMA clocks the first reply. */
 if(!spi_capture_exchange(bus,cmd,discard)||!capture_spi2_idle()){
    dma_deselect();
    __asm__ volatile("cpsie i":::"memory");
    return -1;
 }
 __asm__ volatile("dsb sy":::"memory");
 /* Stock paired launch claims both counters itself. Do not reserve twice. */
 ((void(*)(uintptr_t,uint8_t*,uint8_t*,unsigned))0x080377adu)(iface,d->rx,d->tx,129);
 __asm__ volatile("cpsie i":::"memory");
 d->attempts++;
 unsigned late=0;
 for(unsigned i=0;i<65536;i++){
    if(sem[0]==1&&sem[2]==1&&capture_spi2_idle()){
       __asm__ volatile("dsb sy":::"memory");
       dma_deselect();
       uint32_t ticks=timer_forward(before,CAPTURE_SYSTICK_VALUE,period);
       d->last_ticks=ticks;if(ticks>d->max_ticks)d->max_ticks=ticks;
       if(DMA_REG(0x4002605cu)||DMA_REG(0x40026074u))return 2;
       return late||ticks>period/2?2:1;
    }
    if(!(i&63u)&&timer_forward(before,CAPTURE_SYSTICK_VALUE,period)>period/2)late=1;
 }
 /* Never retry after an incomplete retirement. Isolate the DSP from
    residual clocks and quarantine both permanent buffers until reboot. */
 dma_deselect();
 return -1;
}
#undef DMA_REG
#endif
