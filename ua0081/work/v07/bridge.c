/* Host-side reference format for a proposed DSP mailbox. No SPI driver.
   Compile this translation unit alone. High byte of each 24-bit word first.
   Transport must enforce block boundaries and stable ownership until read. */
#include "tracks_usb.c"
enum { WORDS=45 };
typedef struct {unsigned valid,next,lost,bad;} Link;
static uint8_t getbyte(const uint32_t *p,unsigned i){
 return p[i/3]>>(16-8*(i%3));
}
static uint32_t check24(const uint32_t *p){
 /* Fletcher sums over the header and payload, including zero padding. */
 unsigned a=0,b=0;
 for(unsigned i=0;i<132;i++){
    a=(a+getbyte(p,i))%4095;
    b=(b+a)%4095;
 }
 return (b<<12)|a;
}
void pack32(uint32_t *p,const int16_t *pcm,uint16_t seq){
 p[0]=0xa50000u|seq;
 for(unsigned i=1;i<44;i++)p[i]=0;
 for(unsigned i=0;i<128;i++){
   uint32_t byte=((uint16_t)pcm[i/2]>>(8*(i%2)))&255;
   p[1+i/3]|=byte<<(16-8*(i%3));
 }
 p[44]=check24(p);
}
int unpack32(Link *l,const uint32_t *p,unsigned words,int16_t *pcm){
 if(words!=WORDS||(p[0]>>16)!=0xa5||(p[43]&255)||p[44]!=check24(p)){
    l->bad++;return 0;
 }
 unsigned seq=p[0]&65535;
 if(l->valid){
    unsigned delta=(seq-l->next)&65535;
    if(delta>=32768){l->bad++;return 0;}
    l->lost+=delta;
 }
 for(unsigned i=0;i<64;i++)
   pcm[i]=(int16_t)(getbyte(p+1,i*2)+256*getbyte(p+1,i*2+1));
 l->valid=1;l->next=(seq+1)&65535;
 return 1;
}
#if CAP==2
int to_usb(Device *d,Link *l,const uint32_t *p,unsigned words){
 int16_t pcm[64];
 if(!d->rec)return 0;
 unsigned prev=l->lost;
 if(!unpack32(l,p,words,pcm)){set_alt(d,3,1);return 0;}
 if(prev!=l->lost)set_alt(d,3,1);
 return record32(d,pcm);
}
int from_usb(Device *d,uint32_t *p,uint16_t seq){
 int16_t pcm[64];
 int active=render32(d,pcm);
 pack32(p,pcm,seq);
 return active;
}
#endif
#ifdef BRIDGE_TEST
#include <stdio.h>
#include <assert.h>
static int16_t tone(unsigned n){return (int16_t)(n*31337u+12345u);}
int main(void){
 Device d={.ports={130,2,131}};Link l={0};
 uint32_t p[WORDS];int16_t x[64],y[64];uint8_t usb[196];
 set_alt(&d,3,1);set_alt(&d,4,1);
 unsigned seq=0,tx=0,rx=0;
 for(unsigned ms=0;ms<60000;ms++){
    for(unsigned j=0;j<1+ms%2;j++){
       for(unsigned i=0;i<64;i++)x[i]=tone(tx++);
       pack32(p,x,seq++);
       assert(to_usb(&d,&l,p,WORDS));
    }
    unsigned n=usb_in(&d,130,usb,sizeof usb);
    if(!n){assert(ms<4);continue;}
    for(unsigned i=0;i<n;i+=2)assert((int16_t)(usb[i]+256*usb[i+1])==tone(rx++));
 }
 assert(!l.lost&&!l.bad&&rx+2*d.q.ic==tx);
 assert(!unpack32(&l,p,WORDS,y));
 assert(!unpack32(&l,p,WORDS-1,y));
 pack32(p,x,seq+1);
 for(unsigned bit=0;bit<WORDS*24;bit++){
    p[bit/24]^=1u<<(bit%24);
    assert(!unpack32(&l,p,WORDS,y));
    p[bit/24]^=1u<<(bit%24);
 }
 assert(to_usb(&d,&l,p,WORDS)&&l.lost==1&&d.q.ic==32);
 Link back={0};unsigned played=0,blocks=0;
 for(unsigned ms=0;ms<60000;ms++){
   for(unsigned i=0;i<96;i++){
     uint16_t v=tone(ms*96+i);
     usb[2*i]=v;usb[2*i+1]=v>>8;
   }
   assert(usb_out(&d,2,usb,192));
   for(unsigned j=0;j<1+ms%2;j++){
     int active=from_usb(&d,p,blocks++);
     assert(unpack32(&back,p,WORDS,y));
     assert(active==(ms>=3));
     for(unsigned i=0;i<64;i++)assert(y[i]==(active?tone(played++):0));
   }
 }
 assert(played+2*d.q.oc==60000*96);
 printf("%u playback samples OK\n",played);
 printf("%u blocks, %u capture samples, wrap, gap, duplicate, truncation and 1080 bit flips OK\n",seq,rx);
}
#endif
