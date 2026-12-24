/* Caller holds the stock DSP lock from the address phase through retirement.
   Use the loader's TX-only function with a fixed, discard RX destination. */
static int tx_dma(State *s,uint8_t *bytes){
 TxPipeline *t=&s->tx;
 unsigned mask,exception,priority;
 __asm__ volatile("mrs %0, primask\n mrs %1, ipsr\n mrs %2, basepri":"=r"(mask),"=r"(exception),"=r"(priority));
 if(mask||exception||priority||!capture_spi2_idle())return 0;
 uintptr_t iface=DMA_REG(0x20000320u);
 if(iface<0x20000000u||iface>0x20044e40u||(iface&3)||
    (DMA_REG(0xe000ed14u)&(1u<<16))||!(DMA_REG(0x40023840u)&(1u<<14))||
    !dma_handle_ok(DMA_REG(iface+12),0x40026058u)||
    !dma_handle_ok(DMA_REG(iface+16),0x40026070u)||
    DMA_REG(0x40026060u)!=0x4000380cu||DMA_REG(0x40026078u)!=0x4000380cu||
    (DMA_REG(0x40026058u)&~0x400u)!=0x10014u||DMA_REG(0x40026070u)!=0x10454u||
    DMA_REG(0x4002605cu)||DMA_REG(0x40026074u)||
    DMA_REG(0x40003800u)!=0x347u||DMA_REG(0x40003804u)!=0x1703u){
    t->mode=3;return 0;
 }
 volatile uint8_t *sem=(volatile uint8_t*)iface;
 if(sem[0]!=1||sem[2]!=1)return 0;
 CaptureSpi b;
 b.mmio=(DspSpiMmio){SPI2_4486,DWT_CYCLES_4486};
 b.period=CAPTURE_SYSTICK_RELOAD+1u;b.poll.cycle_limit=b.period/8;
 b.timing=&s->w.timing;
 uint8_t cmd[3]={0,PCM_BASE>>8,PCM_BASE&255},discard[3];
 *DSP_WRITE_ADDRESS_4486=UINT16_MAX;
 if(!spi_capture_begin(&b))return -1;
 int ok=spi_capture_exchange(&b,cmd,discard);
 if(!spi_capture_end(&b)||!ok)return -1;
 __asm__ volatile("cpsid i":::"memory");
 if(sem[0]!=1||sem[2]!=1||!capture_spi2_idle()){
   __asm__ volatile("cpsie i":::"memory");return 0;
 }
 SPI_STOCK_GPIO(0x080291b9u);
 __asm__ volatile("dsb sy":::"memory");
 ((void(*)(uintptr_t,uint8_t*,unsigned))0x080377dfu)(iface,bytes,129);
 __asm__ volatile("cpsie i":::"memory");
 tx_preview(t,&s->play.queue);
 for(unsigned i=0;i<65536;i++){
   if(sem[0]==1&&sem[2]==1&&capture_spi2_idle()){
      __asm__ volatile("dsb sy":::"memory");
      dma_deselect();
      if(DMA_REG(0x4002605cu)||DMA_REG(0x40026074u)){t->mode=4;return -1;}
      return 1;
   }
 }
 dma_deselect();t->mode=4;return -1;
}
static int tx_payload(StockStream *bus,uint8_t block[64][3]){
 State *s=bus->ctx;
 TxPipeline *t=&s->tx;
 uint8_t *bytes=t->data[t->index];
 if(t->mode==4)return -1;
 if(t->mode<2){
   int rc=tx_dma(s,bytes);
   if(rc<0)return -1;
   if(rc){
     if(!t->mode||!(t->writes&4095u)){
       unsigned varied=0;
       for(unsigned i=0;i<129;i+=3){
          uint32_t got;
          if(!spi_read4486(&s->w.timing,PCM_BASE+i/3,&got))return -1;
          unsigned expected=(bytes[i]<<16)|(bytes[i+1]<<8)|bytes[i+2];
          if(got!=expected){t->mode=2;break;}
          varied+=bytes[i]!=bytes[i+2];
       }
       if(t->mode!=2&&varied>=4)t->mode=1;
     }
     if(t->mode==1){t->writes++;return 1;}
   }
 }
 /* A prefetched block has no stack copy. Reconstruct for both fallback paths. */
 for(unsigned i=0;i<64;i++){block[i][1]=bytes[2*i];block[i][2]=bytes[2*i+1];}
 return pb_payload(bus,block);
}
