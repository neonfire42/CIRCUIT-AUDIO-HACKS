/* Read-only snapshot. Never read SPI DR or write peripheral registers. */
static unsigned dma_snapshot(uint8_t *p){
 #define REG32(a) (*(volatile const uint32_t *)(uintptr_t)(a))
 uint32_t clocks=REG32(0x40023830u),apb=REG32(0x40023840u);
 volatile uint32_t v[12];v[0]=clocks;v[1]=apb;v[2]=REG32(0xe000ed14u);for(unsigned i=3;i<12;i++)v[i]=0;
 if(clocks&(1u<<21)){
   for(unsigned i=0;i<2;i++){
     unsigned addr=0x40026058u+i*24;
     v[3+i*3]=REG32(addr);
     v[4+i*3]=REG32(addr+4);
     v[5+i*3]=REG32(addr+8);
   }
 }
 if(apb&(1u<<14)){v[9]=REG32(0x40003800u);v[10]=REG32(0x40003804u);}
 uintptr_t iface=REG32(0x20000320u);
 if(iface>=0x20000000u&&iface<=0x20044e50u&&!(iface&3u))
    v[11]=REG32(iface)&0xffffff;
 #undef REG32
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=87;p[5]=1;
 unsigned n=6;
 for(unsigned i=0;i<12;i++)
   for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}
 p[n++]=247;return n;
}
