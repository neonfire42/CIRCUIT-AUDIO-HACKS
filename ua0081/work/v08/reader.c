/* Serialized, one consumer. The SPI adapter must report successful transfers
   and deliver right-aligned 24-bit words. Stop on any uncertain ACK. */
#include "bridge.c"
typedef struct {unsigned slot,halt;} Reader;
typedef int (*Read24)(void *,unsigned,uint32_t *);
typedef int (*Write24)(void *,unsigned,uint32_t);
int snapshot(Reader *r,void *ctx,Read24 rd,Write24 wr,uint32_t out[64]){
 if(r->halt)return -1;
 unsigned flag=0x3d83+r->slot,base=0x3d90+r->slot*64;
 uint32_t state;
 if(!rd(ctx,flag,&state)||state>1)return -1;
 if(!state)return 0;
 for(unsigned i=0;i<64;i++)if(!rd(ctx,base+i,out+i))return -1;
 if(!wr(ctx,flag,0)){r->halt=1;return -1;}
 r->slot^=1;
 return 1;
}
#ifdef READER_TEST
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t mem[16384];unsigned fail;} Mock;
static int rd(void *c,unsigned a,uint32_t *v){
 Mock *m=c;if(a==m->fail)return 0;*v=m->mem[a];return 1;
}
static int wr(void *c,unsigned a,uint32_t v){
 Mock *m=c;m->mem[a]=v;return m->fail!=1;
}
int main(void){
 Mock m={0};Reader r={0};uint32_t out[64];
 assert(!snapshot(&r,&m,rd,wr,out));
 for(unsigned n=0;n<128;n++){
    unsigned slot=n%2,flag=0x3d83+slot,base=0x3d90+64*slot;
    m.mem[flag]=1;
    for(unsigned i=0;i<64;i++)m.mem[base+i]=n*64+i;
    m.fail=base+n%64;
    assert(snapshot(&r,&m,rd,wr,out)==-1&&m.mem[flag]&&r.slot==slot);
    m.fail=0;
    assert(snapshot(&r,&m,rd,wr,out)==1&&!m.mem[flag]);
    for(unsigned i=0;i<64;i++)assert(out[i]==n*64+i);
 }
 m.mem[0x3d83]=1;m.fail=1;
 assert(snapshot(&r,&m,rd,wr,out)==-1&&r.halt);
 puts("reader retry and uncertain ACK tests passed");
}
#endif
