/* Alternative to snapshot(). Call only when USB capture has queue space.
   One consumer, right-aligned words. Halt and reset both sides on lost ACK. */
#include "reader.c"
int pump(Reader *r,Device *d,void *ctx,Read24 rd,Write24 wr){
 if(r->halt)return -1;
 if(!d->rec||d->q.ic>N-32)return 0;
 unsigned flag=0x3d83+r->slot,base=0x3d90+r->slot*64;
 uint32_t word;
 if(!rd(ctx,flag,&word)||word>1)return -1;
 if(!word)return 0;
 uint8_t bytes[129];
 for(unsigned i=0;i<43;i++){
   if(!rd(ctx,base+i,&word)||word>0xffffff)return -1;
   bytes[3*i]=word>>16;bytes[3*i+1]=word>>8;bytes[3*i+2]=word;
 }
 if(bytes[128])return -1;
 int16_t pcm[64];
 for(unsigned i=0;i<64;i++)pcm[i]=(int16_t)(256*bytes[2*i]+bytes[2*i+1]);
 if(!wr(ctx,flag,0)){r->halt=1;return -1;}
 r->slot^=1;
 return record32(d,pcm);
}
#ifdef PACK_TEST
#include <stdio.h>
#include <assert.h>
static uint32_t x[16384];
static int get(void *ctx,unsigned a,uint32_t *v){(void)ctx;*v=x[a];return 1;}
static int put(void *ctx,unsigned a,uint32_t v){(void)ctx;x[a]=v;return 1;}
int main(void){
 Reader r={0};Device d={.ports={130,2,131}};
 set_alt(&d,3,1);unsigned n=0;
 for(unsigned i=0;i<1024;i++){
    unsigned s=i%2;
    x[0x3d83+s]=1;
    for(unsigned j=0;j<43;j++){
      unsigned char b[3];assert(fread(b,1,3,stdin)==3);
      x[0x3d90+64*s+j]=b[0]*65536u+b[1]*256u+b[2];
    }
    assert(pump(&r,&d,0,get,put)==1);
    while(d.q.ic>=192){
      uint8_t bytes[196];unsigned len=usb_in(&d,130,bytes,sizeof bytes);
      assert(len==192);
      for(unsigned j=0;j<len;j+=2){
        assert((bytes[j]+256u*bytes[j+1])==((n*31337u)&65535u));n++;
      }
    }
 }
 assert(n+2*d.q.ic==65536);
 printf("%u USB samples verified, %u queued\n",n,2*d.q.ic);
}
#endif
