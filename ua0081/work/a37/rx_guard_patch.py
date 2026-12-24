from probe import change

STATUS = """static unsigned rx_guard_status(uint8_t *p){
 State *s=bound_state();
 if(!s)return 0;
 const uint32_t *guard=s->rx_guard;
 const uint8_t header[]={240,125,67,66,90,1};
 unsigned n=0;
 for(unsigned i=0;i<sizeof(header);i++)p[n++]=header[i];
 for(unsigned i=0;i<8;i++){
    uint32_t value=guard[i];
    for(unsigned j=0;j<5;j++){p[n++]=value&127;value>>=7;}
 }
 p[n++]=247;
 return n;
}
"""

def apply(work):
    runtime=work/'a16/runtime.c'
    change(runtime,'DmaCapture rx_dma; } State;',
           'DmaCapture rx_dma; uint32_t rx_guard[8]; } State;')
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004dab8','0x2004da98'))
    change(runtime,'    int result=decide_dma(d,bytes,reference,dma_transfer(d,f->slot,&bus));','''
    uint32_t *guard=s->rx_guard;
    unsigned addr=slot_payload(f->slot),flag=slot_ready(f->slot);
    if(reference){
       guard[0]++;
       guard[1]=f->slot;
       guard[2]=((uint32_t)bytes[0]<<16)|((uint32_t)bytes[1]<<8)|bytes[2];
       guard[3]=guard[4]=guard[5]=guard[6]=UINT32_MAX;
       guard[7]=0;
       if(!spi_read4486(t,flag,guard+3)||guard[3]!=1||
          !spi_read4486(t,addr,guard+4)){
          guard[7]=1;t->burst=3;return -1;
       }
    }
    int transfer=dma_transfer(d,f->slot,&bus);
    if(reference&&transfer==1){
       guard[5]=((uint32_t)d->rx[3]<<16)|((uint32_t)d->rx[4]<<8)|d->rx[5];
       if(!spi_read4486(t,flag,guard+6)||guard[6]!=1){
          guard[7]=2;t->burst=3;return -1;
       }
       if(guard[4]!=guard[5]){
          guard[7]=3;
          d->reason=6;d->fallback++;
          transfer=0;
       }else if(guard[2]!=guard[4]){
          guard[7]=4;
       }
    }else if(reference)guard[7]=5;
    int result=decide_dma(d,bytes,reference,transfer);''')
