from probe import change

def apply(work):
    short=work/'a17/short_reply.h'
    source=short.read_text()
    exchange=source[source.index('__attribute__((always_inline))'):source.index('#ifdef AUDIO_DIRECT36\n/* Both')]
    exchange=exchange.replace('short_exchange','packed_reply').replace(
        '#else\nstatic int packed_reply(\n#endif\n','')
    exchange=exchange.replace(' if(tx[0]!=0x40)return spi_capture_exchange(ctx,tx,rx);\n','')
    exchange=exchange.replace(' PUT(0);PUT(1);GET(0);PUT(2);GET(1);GET(2);',''' /* One halfword queues the first two 8-bit frames in FIFO order.
    Keep the RX threshold and the third byte access unchanged. */
 WAIT_FOR(DSP_SPI_TXE);
#ifdef SHORT_MODEL
 SHORT_SEND_PAIR((unsigned)tx[0]|((unsigned)tx[1]<<8));
#else
 *(volatile uint16_t *)&regs->dr=(uint16_t)(tx[0]|((unsigned)tx[1]<<8));
#endif
 sent=2;
 GET(0);PUT(2);GET(1);GET(2);''')
    change(short,'#ifdef AUDIO_DIRECT36\n/* Both',exchange+'\n#ifdef AUDIO_DIRECT36\n/* Both')
    change(short,'static __attribute__((noinline)) int direct36(void *ctx,uint8_t out[129]){','''static __attribute__((noinline)) int packed36(void *ctx,uint8_t out[129]){
 const uint8_t reply[3]={0x40,0,0};
 for(unsigned i=0;i<43;i++)
   if(!packed_reply(ctx,reply,out+3*i))return 0;
 return 1;
}
static __attribute__((noinline)) int direct36(void *ctx,uint8_t out[129]){''')
    burst=work/'a17/burst.h'
    change(burst,'static int read_slot_burst(const DspWire *wire,unsigned slot,uint8_t scratch[129]){',
           'static int read_slot_burst_mode(const DspWire *wire,unsigned slot,uint8_t scratch[129],int packed){')
    change(burst,' if(ok)ok=direct36(wire->context,scratch);',' if(ok)ok=packed?packed36(wire->context,scratch):direct36(wire->context,scratch);')
    with burst.open('a') as f:
        f.write('''\nstatic int read_slot_burst(const DspWire *wire,unsigned slot,uint8_t scratch[129]){
 return read_slot_burst_mode(wire,slot,scratch,0);
}\n''')
    runtime=work/'a16/runtime.c'
    change(runtime,'unsigned workload_pad;', 'unsigned capture_packed;')
    change(runtime,''' if(!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
 if(!decode_burst_pcm''',''' int check=s->capture_packed<16||!(f->blocks&127u);
 if(s->capture_packed==17){
    if(!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
 }else{
    if(!read_slot_burst_mode(&wire,f->slot,bytes,1)){t->burst=3;return -1;}
    if(check){
       uint8_t reference[129];
       if(!read_slot_burst(&wire,f->slot,reference)){t->burst=3;return -1;}
       unsigned difference=0,changes=0;
       for(unsigned i=0;i<129;i++){
          difference|=bytes[i]^reference[i];
          if(i>=2&&i<128&&(i&1))changes+=reference[i]!=reference[i-2]||reference[i-1]!=reference[i-3];
          bytes[i]=reference[i];
       }
       if(difference)s->capture_packed=17;
       else if(s->capture_packed<16&&changes>=16)s->capture_packed++;
    }else if(bytes[128]){
       s->capture_packed=17;
       if(!read_slot_burst(&wire,f->slot,bytes)){t->burst=3;return -1;}
    }
 }
 if(!decode_burst_pcm''')
