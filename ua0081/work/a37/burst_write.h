/* Enter only with DSP lock held and READY clear. Never address the
   control words during the burst. Publish still uses the stock framing. */
static int pb_burst_raw(State *s,const uint8_t *bytes){
 CaptureSpi b;
 b.mmio=(DspSpiMmio){SPI2_4486,DWT_CYCLES_4486};
 b.period=CAPTURE_SYSTICK_RELOAD+1u;b.poll.cycle_limit=b.period/8;
 b.timing=&s->w.timing;
 uint8_t cmd[3]={0,PCM_BASE>>8,PCM_BASE&255},discard[3];
 *DSP_WRITE_ADDRESS_4486=UINT16_MAX;
 if(!spi_capture_begin(&b))return 0;
 int ok=spi_capture_exchange(&b,cmd,discard);
 if(!spi_capture_end(&b)||!ok||!capture_spi2_idle())return 0;
 SPI_STOCK_GPIO(0x080291b9u);
 for(unsigned i=0;i<129&&ok;i+=3)ok=pb_exchange(&b,bytes+i,discard);
 return spi_capture_end(&b)&&ok;
}
static int pb_payload(StockStream *bus,uint8_t block[64][3]){
 State *s=bus->ctx;
 uint8_t bytes[129];
 for(unsigned i=0;i<64;i++){
    bytes[2*i]=block[i][1];bytes[2*i+1]=block[i][2];
 }
 bytes[128]=0;
 if(s->burst_state!=2){
    if(!pb_burst_raw(s,bytes))return -1;
    if(!s->burst_state||!(s->sent_blocks&4095u)){
       unsigned varied=0,match=1;
       for(unsigned i=0;i<129;i+=3){
          uint32_t got;
          if(!spi_read4486(&s->w.timing,PCM_BASE+i/3,&got))return -1;
          unsigned expect=(bytes[i]<<16)|(bytes[i+1]<<8)|bytes[i+2];
          if(got!=expect){match=0;break;}
          varied+=bytes[i]!=bytes[(i+2)%129];
       }
       if(!match){s->burst_state=2;return 0;}
       if(varied>=4)s->burst_state=1;
       if(!s->burst_state)return 0;
    }
    s->burst_blocks++;
    return 1;
 }
 return 0;
}
