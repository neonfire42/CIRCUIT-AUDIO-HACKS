#define main adapter_fault_cases
#include "dma_adapter_test.c"
#undef main
int main(void){
 Stream rx={.peripheral=0x4000380c,.cr=0x10014},tx={.peripheral=0x4000380c,.cr=0x10454};
 uint8_t a=1,b=1,ref[129]={0},packet[129];uint16_t cache=0;uint32_t sr=2;
 Transport t={&rx,&tx,&a,&b,&sr,&cache,0,prep,sel,sync_cache,start_dma,errors,0,0,0,0,0,0};
 t.context=&t;Shadow s={0};DmaOps d;bind_shadow(&d,&t);
 for(unsigned k=0;k<1024;k++){
    assert(fread(packet,1,129,stdin)==129);
    unsigned slot=k%26,addr=slot<23?0x3400+44*slot:0x3d90+44*(slot-23);
    for(unsigned i=0;i<64;i++){
      unsigned sample=((64*k+i)*31337u)&65535;
      ref[i*2]=sample>>8;ref[i*2+1]=sample;
    }
    order=0;
    assert(shadow_start(&s,&d,0,7,slot,ref)==0&&order==2);
    assert(s.tx[0]==128&&256u*s.tx[1]+s.tx[2]==addr);
    for(unsigned i=0;i<129;i++){
      assert(s.tx[3+i]==(i%3?0:64));
      s.rx[3+i]=packet[i];
    }
    if(k%2){rx.cr=0;rx.remaining=0;a=1;}
    else{tx.cr=0x10454;tx.remaining=0;b=1;}
    assert(!shadow_poll(&s,&d,20,7,slot)&&selected);
    rx.cr=0x10414;rx.remaining=tx.remaining=0;tx.cr=0x10454;a=b=1;
    assert(shadow_poll(&s,&d,50,7,slot)==SHADOW_MATCH&&!selected);
 }
 assert(getchar()==EOF);
 puts("1024 blocks / 32768 stereo frames matched with alternating completion order");
}
