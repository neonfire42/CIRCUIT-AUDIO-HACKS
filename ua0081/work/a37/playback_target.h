/* Called from stock DSP pass under its semaphore. USB interrupts stay
   enabled for SPI. Only the queue snapshot needs IRQ exclusion. */
static int pb_read(void *ctx,unsigned a,uint32_t *v){
 State *s=ctx;
 return (a==MODE_ADDR||a==READY_ADDR)&&spi_read4486(&s->w.timing,a,v);
}
static int pb_write(void *ctx,unsigned a,uint32_t value){
 State *s=ctx;
 if(a<PCM_BASE||a>READY_ADDR||value>0xffffff||
    (a==MODE_ADDR&&value&&value!=PLAY_ENABLE)||(a==READY_ADDR&&value>1))return 0;
 CaptureSpi b;
 b.mmio=(DspSpiMmio){SPI2_4486,DWT_CYCLES_4486};
 b.period=CAPTURE_SYSTICK_RELOAD+1u;b.poll.cycle_limit=b.period/8;
 b.timing=&s->w.timing;
 uint8_t reply[3],cmd[3]={0,a>>8,a},data[3]={value>>16,value>>8,value};
 unsigned next=*DSP_WRITE_ADDRESS_4486;
 *DSP_WRITE_ADDRESS_4486=UINT16_MAX;
 if(next!=a||a==PCM_BASE||a>=MODE_ADDR){
   if(!spi_capture_begin(&b))return 0;
   int ok=spi_capture_exchange(&b,cmd,reply);
   if(!spi_capture_end(&b)||!ok)return 0;
 }
 if(!capture_spi2_idle())return 0;
 SPI_STOCK_GPIO(0x080291b9u);
 int ok=spi_capture_exchange(&b,data,reply);
 if(!spi_capture_end(&b)||!ok)return 0;
 *DSP_WRITE_ADDRESS_4486=a+1;
 return 1;
}
static void pb_worker(State *s){
 PlaybackWorker *w=&s->pump;
 PlaybackUSB *u=&s->play;
 Gate *g=&s->e.ep.g;
 if(!w->stream.running&&!u->queue.active)return;
 if(w->stream.failed||s->w.probe!=DSP_PROBE_DONE)return;
 w->stream.ctx=s;w->stream.cache=DSP_WRITE_ADDRESS_4486;
 w->stream.read24=pb_read;w->stream.write24=pb_write;
 if(g->suspended||g->stopping==4||!g->a.board.ctl.configured||g->a.board.failed||!s->advertised||!s->e.ep.owned){
    if(w->stream.running)switch_mailbox(&w->stream,0);
    return;
 }
 if(play_service(w,u)==PB_SENT)s->sent_blocks++;
}
