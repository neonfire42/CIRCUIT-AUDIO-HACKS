#include "dma_shadow.c"
#include <assert.h>
#include <stdio.h>
typedef struct {unsigned serial,cancel,n;int state,launch;uint8_t data[129];} Fake;
static int start(void *ctx,const uint8_t *tx,uint8_t *rx,unsigned n,unsigned id){
 Fake *f=ctx;f->serial=id;
 assert(n==132&&tx[0]==128);
 for(unsigned i=3;i<n;i++){assert(tx[i]==(i%3?0:64));rx[i]=f->data[i-3];}
 return f->launch;
}
static int poll(void *ctx,unsigned id,unsigned *n){
 Fake *f=ctx;assert(id==f->serial);*n=f->n;return f->state;
}
static void cancel(void *ctx,unsigned id){
 Fake *f=ctx;assert(id==f->serial);assert(!f->cancel++);
}
int main(void){
 Fake f={.launch=1,.n=132};DmaOps d={&f,start,poll,cancel};
 Shadow s={0};
 assert(shadow_start(&s,&d,0,1,0,f.data)==SHADOW_SKIP);
 for(int i=0;i<128;i++)f.data[i]=i*53;
 for(unsigned k=0;k<26;k++){
    assert(!shadow_start(&s,&d,0xffffff80,1,k,f.data));
    assert(s.tx[1]*256u+s.tx[2]==(k<23?0x3400+44*k:0x3d90+44*(k-23)));
    f.state=0;assert(!shadow_poll(&s,&d,0,1,k));
    f.state=1;assert(shadow_poll(&s,&d,50,1,k)==SHADOW_MATCH);
 }
 for(unsigned i=0;i<129;i++){
    Shadow v={0};assert(!shadow_start(&v,&d,0,1,1,f.data));v.rx[3+i]^=1;
    assert(shadow_poll(&v,&d,100,1,1)==SHADOW_BAD&&v.failed);
 }
 for(unsigned i=0;i<132;i++){
    Shadow v={0};f.n=i;assert(!shadow_start(&v,&d,0,1,1,f.data));
    assert(shadow_poll(&v,&d,100,1,1)==SHADOW_FAULT);
 }
 f.n=132;f.state=0;
 assert(!shadow_start(&s,&d,0,1,1,f.data));
 assert(!shadow_poll(&s,&d,667,1,1)&&s.live&&f.cancel==1);
 assert(!shadow_poll(&s,&d,900,1,1)&&s.live&&f.cancel==1);
 f.state=1;assert(shadow_poll(&s,&d,901,1,1)==SHADOW_TIMEOUT&&!s.live);
 printf("DMA shadow: %zu bytes; 26 slots, 129 corrupt replies, 132 truncations and delayed retirement passed\n",sizeof s);
}
