#include "dma_adapter.c"
#include <assert.h>
#include <stdio.h>
static unsigned selected,order,err;
static int prep(void *p,Snapshot *s){
 (void)p;*s=(Snapshot){.cr1=0x347,.cr2=0x1703,.sr=2,.exclusive=1,.clocked=1,
 .rx_free=1,.tx_free=1,.cache_ready=1,.slot_owned=1,.main_dsp=1};return 1;
}
static void sel(void *p,int on){(void)p;assert(selected!=(unsigned)on);selected=on;}
static void sync_cache(void *p,const uint8_t *src,uint8_t *dst,unsigned n,int done){
 (void)p;(void)done;assert(src&&dst&&n==132&&!selected);
}
static void start_dma(void *p,unsigned tx,void *buf,unsigned n){
 Transport *t=p;assert(selected&&buf&&n==132&&order++==tx);
 Stream *r=tx?t->tx:t->rx;r->cr|=1;r->remaining=n;
}
static unsigned errors(void *p){(void)p;return err;}
int main(void){
 for(unsigned k=0;k<1000;k++){
    Stream rx={.peripheral=0x4000380c,.cr=0x10014},tx={.peripheral=0x4000380c,.cr=0x10454};
    uint8_t a=1,b=1,ref[129]={0};uint16_t cache=0;uint32_t sr=2;
    Transport t={&rx,&tx,&a,&b,&sr,&cache,0,prep,sel,sync_cache,start_dma,errors,0,0,0,0,0,0};
    t.context=&t;Shadow s={0};DmaOps d;bind_shadow(&d,&t);
    order=err=0;
    for(unsigned i=0;i<128;i++)ref[i]=i+k;
    assert(shadow_start(&s,&d,0,1,0,ref)==0&&order==2&&!a&&!b);
    for(unsigned i=0;i<129;i++)s.rx[i+3]=ref[i];
    assert(!shadow_poll(&s,&d,10,1,0));
    rx.cr=0x10414;rx.remaining=0;a=1;
    assert(!shadow_poll(&s,&d,20,1,0)&&selected);
    tx.cr=0x10454;tx.remaining=0;sr=128;
    assert(!shadow_poll(&s,&d,30,1,0)&&selected);
    b=1;assert(!shadow_poll(&s,&d,40,1,0)&&selected);
    if(k%4==1)err=1;
    if(k%4==2)s.rx[5]^=1;
    if(k%4==3)assert(!shadow_poll(&s,&d,700,1,0)&&selected);
    sr=2;
    int expected[]={SHADOW_MATCH,SHADOW_FAULT,SHADOW_BAD,SHADOW_TIMEOUT};
    assert(shadow_poll(&s,&d, k%4==3?701:50,1,0)==expected[k%4]);
    assert(!selected&&!s.live&&!t.active&&cache==65535);
 }
 puts("1000 adapter runs: RX before TX, IRQ retirement, fault, mismatch and timeout passed");
 return 0;
}
