#include "dma_probe.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 Probe d={0}; int16_t pcm[64]={0};
 for(unsigned i=0;i<65536;i++){
    unsigned tag=plan_read(&d,i,UINT32_MAX-50);
    if(i<4096||i>=5120||i%64){assert(!tag);continue;}
    assert(tag&&d.addr==4096+((i-64)%1024)&&d.tx[0]==128);
    assert((d.tx[1]*256u+d.tx[2])==d.addr);
    assert(!plan_read(&d,i,0));
    for(unsigned j=0;j<64;j++){
        unsigned n=3+3*j;
        assert(d.tx[n]==64&&!d.tx[n+1]&&!d.tx[n+2]);
        d.rx[n]=j*7;d.rx[n+1]=j;d.rx[n+2]=123;
    }
    assert(!finish_read(&d,tag-1,100,195,1,0,pcm));
    assert(!finish_read(&d,tag,100,195,0,0,pcm));
    assert(finish_read(&d,tag,100,195,1,0,pcm)==1);
    for(unsigned j=0;j<64;j++)assert(pcm[j]==(int16_t)((j*7<<8)|j));
 }
 for(unsigned n=0;n<195;n++){
    unsigned tag=plan_read(&d,4096,0);
    assert(finish_read(&d,tag,100,n,1,0,pcm)==-1);
 }
 unsigned tag=plan_read(&d,4096,0);
 assert(finish_read(&d,tag,667,195,1,0,pcm)==-1);
 puts("DMA planner: 16 aligned blocks, 195 short lengths, stale and late completions passed");
}
