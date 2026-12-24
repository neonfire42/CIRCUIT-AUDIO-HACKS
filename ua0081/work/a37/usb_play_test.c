#include "usb_play.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned opened,fail,words=912,next=2;
static uint32_t fifo(void *h,uint8_t ep,uint16_t n){
 assert(h&&ep==next++);words+=n;return 0;
}
static uint32_t op(void *h,uint8_t ep,uint8_t kind,uint16_t size){
 assert(h&&kind==1&&size==(ep==131?3:196));
 if(ep==fail)return 1;
 unsigned bit=ep==130?4:ep==2?1:2;assert(!(opened&bit));opened|=bit;return 0;
}
static uint32_t close_ep(void *h,uint8_t ep){
 unsigned bit=ep==130?4:ep==2?1:2;assert(h&&(opened&bit));opened&=~bit;return 0;
}
static uint32_t flush(void *h,uint8_t ep){assert(h&&(ep==130||ep==131));return 0;}
static uint32_t io(void *h,uint8_t ep,uint8_t *data,uint32_t n){
 assert(h&&data&&(ep==2?n==196:ep==131?n==3:ep==130&&n==192));return 0;
}
typedef struct {uint32_t x[45];unsigned calls,fail;uint16_t cache;} Bus;
static int read24(void *ctx,unsigned addr,uint32_t *v){
    Bus *b=ctx;
    assert(addr==READY_ADDR||addr==MODE_ADDR);
    if(++b->calls==b->fail)return 0;
    *v=b->x[addr-PCM_BASE];return 1;
}
static int write24(void *ctx,unsigned addr,uint32_t v){
    Bus *b=ctx;
    assert(addr>=PCM_BASE&&addr<=READY_ADDR&&v<0x1000000);
    if(++b->calls==b->fail)return 0;
    if(addr<MODE_ADDR)assert(!b->x[44]);
    b->cache=addr+1;b->x[addr-PCM_BASE]=v;return 1;
}
int main(void){
 Bus bus={0}; PlaybackWorker w={.stream={.ctx=&bus,.read24=read24,.write24=write24,.cache=&bus.cache}};
 uint8_t stock[94],out[276],reply=0;
 assert(fread(stock,1,94,stdin)==94);
 assert(!duplex_config(out,275,stock)&&duplex_config(out,276,stock)==276);
 assert(out[2]+256*out[3]==276&&out[4]==5&&!memcmp(stock+5,out+5,89));
 unsigned mask=0;
 for(unsigned i=94;i<276;i+=out[i]){
    assert(out[i]>=2&&i+out[i]<=276);
    if(out[i+1]==5){
       unsigned ep=out[i+2];
       assert(ep==130||ep==2||ep==131);
       if(ep==2)assert(out[i+8]==131);
       mask|=ep==130?4:ep==2?1:2;
    }
 }
 assert(mask==7);
 stock[68]=2;assert(!duplex_config(out,276,stock));
 Board b={.open=op,.tx=fifo,.send=io,.recv=io,.close=close_ep,.flush=flush};
 b.usb=b.pcd=&b;
 PlaybackUSB u={0};
 assert(setup_fifos(&b)&&words==992);
 configure(&b.ctl,1);
 assert(change(&b.ctl,3,1)==ACK&&submit(&b,130));
 uint8_t set[]={1,11,1,0,4,0,0,0},get[]={129,10,0,0,4,0,1,0};
 fail=131;assert(play_setup(&b,&u,set,&reply)==STALL&&opened==4);fail=0;
 for(unsigned k=0;k<1000;k++){
    set[2]=1;
    assert(play_setup(&b,&u,set,&reply)==ACK&&opened==7);
    assert(play_setup(&b,&u,get,&reply)==SEND&&reply==1);
    assert(play_complete(&b,&u,1,0,64)==FORWARD);
    assert(play_complete(&b,&u,130,0,192)==FORWARD);
    unsigned old=u.tag[0];
    for(unsigned n=0;n<6;n++){
        for(unsigned i=0;i<192;i++)u.packet[i]=i;
        assert(play_complete(&b,&u,2,u.tag[0],192)==ACK);
        assert(play_complete(&b,&u,131,u.tag[1],3)==ACK);
    }
    assert(play_service(&w,&u)==PB_SENT&&bus.x[43]==PLAY_ENABLE&&bus.x[44]);
    assert(bus.x[0]==0x010003&&bus.x[42]==0x7f7e00);
    assert(play_service(&w,&u)==PB_WAIT);
    bus.x[44]=0;
    uint8_t tx[64][3];
    assert(playback_pull(&u.queue,tx)==PB_DATA);
    for(unsigned i=0;i<64;i++)assert(tx[i][1]==(128+2*i+1)%192&&tx[i][2]==(128+2*i)%192);
    assert(play_complete(&b,&u,2,old,192)==STALL);
    assert(play_complete(&b,&u,2,u.tag[0],197)==ACK);
    assert(playback_pull(&u.queue,tx)==PB_MUTE);
    set[2]=0;assert(play_setup(&b,&u,set,&reply)==ACK&&opened==4);
    assert(playback_pull(&u.queue,tx)==PB_ANALOG);
    assert(play_service(&w,&u)==PB_WAIT&&!bus.x[43]&&!bus.x[44]);
    assert(b.pending==1&&finish(&b,130,b.token[0],192)&&submit(&b,130));
 }
 printf("1000 playback cycles, MIDI preserved, capture pending, %u FIFO words, %zu playback bytes\n",words,sizeof u);
}
