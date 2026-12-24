from probe import change

def apply(work):
    runtime=work/'a16/runtime.c'
    change(runtime,'(iface,d->rx+6,d->tx,126);','(iface,d->rx+6,d->tx,12);')
    change(runtime,' d->rx[131]=255;', ' for(unsigned i=6;i<18;i++)d->rx[i]=255;')
    change(runtime,' if(!d->reason){\n\n    uint32_t *guard', ' if(!d->reason&&!d->attempts){\n\n    uint32_t *guard')
    start='''       const uint8_t *raw=d->rx+6;
       unsigned differs=0;
       for(unsigned i=0;i<126;i++)differs|=raw[i]^bytes[i+3];
       if(differs&&!s->rx_prefix_valid){'''
    change(runtime,start,'''       const uint8_t *raw=d->rx+6;
       if(!s->rx_prefix_valid){''')
    change(runtime,'for(unsigned i=0;i<117;i++)score+=bytes[i+3]==raw[i+offset];',
           'for(unsigned i=0;i<12-offset;i++)score+=bytes[i+3]==raw[i+offset];')
    change(runtime,'    int result=decide_dma(d,bytes,reference,transfer);','''    /* Short probe data never enters the recording queue. */
    int result=transfer<0?decide_dma(d,bytes,reference,transfer):reference;''')
