/* USB Audio 1.0 extension for a two-interface MIDI configuration.
   Compile as one translation unit. No hardware registers or flash writes. */
#include "tracks_duplex.c"
#define LE(x) ((x)&255),((x)>>8)
#define IFACE(i,a,n,s) 9,4,i,a,n,1,s,0,0
#define AS(i,e,t,n) IFACE(i,0,0,2), IFACE(i,1,e,2), \
  7,36,1,t,1,1,0, 11,36,2,1,n,2,16,1,0x80,0xbb,0
#define CS_EP 7,37,1,0,0,0,0
static const uint8_t extension[]={
 IFACE(2,0,0,1), 10,36,1,0,1,52,0,2,3,4,
 12,36,2,1,LE(0x603),0,CAP,LE(CAP==2?3:0),0,0,
 9,36,3,2,LE(0x101),0,1,0,
 12,36,2,3,LE(0x101),0,2,3,0,0,0,
 9,36,3,4,LE(0x603),0,3,0,
 AS(3,1,2,CAP), 9,5,0x82,5,LE(98*CAP),1,0,0, CS_EP,
 AS(4,2,3,2), 9,5,2,5,196,0,1,0,0x83, CS_EP,
 9,5,0x83,0x11,3,0,1,3,0
};
_Static_assert(sizeof extension==174,"descriptor size");
/* Extend a writable COPY. Reject unexpected layout or endpoint collisions. */
unsigned extend_config(uint8_t *d,unsigned len,unsigned capacity){
 if(len<9||len>65535-sizeof extension||capacity<len+sizeof extension||
    d[0]!=9||d[1]!=2||d[2]+256u*d[3]!=len||d[4]!=2)return 0;
 unsigned seen=0,ep=0;
 for(unsigned i=9;i<len;){
    unsigned n=d[i];
    if(n<2||n>len-i)return 0;
    if(d[i+1]==4){
       if(n!=9||seen>=2||d[i+2]!=seen||d[i+3]||d[i+5]!=1||
          d[i+6]!=(seen?3:1)||d[i+4]!=(seen?2:0))return 0;
       seen++;
    }else if(d[i+1]==5){
       if(n<7||seen!=2||(d[i+3]&3)!=2)return 0;
       unsigned bit=d[i+2]==1?1:d[i+2]==129?2:0;
       if(!bit||(ep&bit))return 0;
       ep|=bit;
    }
    i+=n;
 }
 if(seen!=2||ep!=3)return 0;
 for(unsigned i=0;i<sizeof extension;i++)d[len++]=extension[i];
 d[2]=len&255;d[3]=len>>8;d[4]=5;
 return len;
}
typedef struct {Audio q;unsigned rec,play,ready;} Device;
/* Serialize with DMA and endpoint callbacks. Driver must flush stale packets. */
int set_alt(Device *d,unsigned iface,unsigned alt){
 if(alt>1)return 0;
 if(iface==3){d->rec=alt;d->q.ic=d->q.ir=0;}
 else if(iface==4){d->play=alt;d->ready=d->q.oc=d->q.orr=0;}
 else return 0;
 return 1;
}
unsigned usb_in(Device *d,unsigned ep,uint8_t *buf,unsigned room){
 if(ep==0x82&&d->rec){
    if(d->rec==1&&d->q.ic<192)return 0;
    d->rec=2;
    unsigned n=transmit(&d->q,buf,room);
    if(!n)d->rec=1;
    return n;
 }
 if(ep==0x83&&d->play&&room>=3){
    unsigned v=d->ready?feedback(&d->q):48*SCALE;
    for(unsigned i=0;i<3;i++)buf[i]=(v>>(8*i))&255;
    return 3;
 }
 return 0;
}
int usb_out(Device *d,unsigned ep,const uint8_t *p,unsigned bytes){
 if(ep!=2||!d->play)return 0;
 if(!receive(&d->q,p,bytes))return 0;
 if(d->q.oc>=192)d->ready=1;
 return 1;
}
int render32(Device *d,int16_t *out){
 if(d->ready&&playback(&d->q,out))return 1;
 d->ready=0;
 for(unsigned i=0;i<64;i++)out[i]=0;
 return 0;
}
#ifdef CHECK
#include <assert.h>
#include <stdio.h>
int main(void){
 /* Structural fixture only, no real Novation descriptor dump. */
 uint8_t b[1024]={9,2,41,0,2,1,0,128,250,IFACE(0,0,0,1),IFACE(1,0,2,3),
 7,5,1,2,64,0,0,7,5,129,2,64,0,0};
 b[36]=130; assert(!extend_config(b,41,sizeof b));b[36]=129;
 assert(!extend_config(b,41,214));assert(extend_config(b,41,sizeof b)==215);
 unsigned count=0;
 for(unsigned i=0;i<215;i+=b[i]){
    assert(b[i]>=2&&i+b[i]<=215);
    if(b[i+1]==5)count++;
 }
 assert(count==5&&b[4]==5);
 Device d={0};int16_t block[32*CAP]={0},out[64];
 assert(!set_alt(&d,1,1)&&!set_alt(&d,3,2));
 assert(set_alt(&d,3,1)&&set_alt(&d,4,1));
 assert(usb_in(&d,131,b,3)==3&&b[0]==0&&b[1]==0&&b[2]==12);
 assert(!render32(&d,out)&&!usb_in(&d,130,b,sizeof b));
 for(int i=0;i<6;i++)assert(capture(&d.q,block));
 assert(usb_in(&d,130,b,sizeof b)==96*CAP);
 for(int i=0;i<4;i++)assert(usb_out(&d,2,b,192));
 for(int i=0;i<6;i++)assert(render32(&d,out));
 assert(!render32(&d,out));
 assert(set_alt(&d,4,0)&&!usb_out(&d,2,b,192)&&!usb_in(&d,131,b,3));
 assert(set_alt(&d,3,0)&&!d.q.ic);
 printf("%d channels, %zu bytes state OK\n",CAP,sizeof d);
}
#endif
