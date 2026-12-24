from probe import change

STATUS = """static unsigned rx_prefix_status(uint8_t *p){
 State *s=bound_state();
 if(!s)return 0;
 const uint8_t header[]={240,125,67,66,91,1};
 unsigned n=0;
 for(unsigned i=0;i<sizeof(header);i++)p[n++]=header[i];
 p[n++]=s->rx_prefix_valid;
 for(unsigned i=0;i<24;i++){
    unsigned byte=s->rx_prefix[i];
    p[n++]=byte&127;p[n++]=byte>>7;
 }
 for(unsigned i=0;i<10;i++)p[n++]=s->rx_scores[i];
 p[n++]=247;
 return n;
}
"""

def apply(work):
    runtime=work/'a16/runtime.c'
    # Grow by a multiple of 32 to retain the existing DMA buffer alignment.
    change(runtime,'uint32_t rx_guard[16]; } State;',
           'uint32_t rx_guard[16]; uint8_t rx_prefix[24],rx_scores[10],rx_prefix_valid,rx_pad[29]; } State;')
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004da78','0x2004da38'))
    change(runtime,'''    int transfer=dma_transfer(d,f->slot,&bus);
    if(reference&&transfer==1){''','''    int transfer=dma_transfer(d,f->slot,&bus);
    if(reference&&transfer==1){
       const uint8_t *raw=d->rx+6;
       unsigned differs=0;
       for(unsigned i=0;i<126;i++)differs|=raw[i]^bytes[i+3];
       if(differs&&!s->rx_prefix_valid){
          for(unsigned i=0;i<12;i++){
             s->rx_prefix[i]=bytes[i+3];
             s->rx_prefix[i+12]=raw[i];
          }
          for(unsigned offset=0;offset<10;offset++){
             unsigned score=0;
             for(unsigned i=0;i<117;i++)score+=bytes[i+3]==raw[i+offset];
             s->rx_scores[offset]=score;
          }
          s->rx_prefix_valid=1;
       }''')
