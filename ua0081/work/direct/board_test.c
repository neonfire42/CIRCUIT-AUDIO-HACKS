#include "board.c"
#include <assert.h>
#include <stdio.h>
static int next=1,total=528,err;
static unsigned calls;
static uint32_t size(void *h,uint8_t ep,uint16_t words){
 assert(h&&ep==next++);total+=words;return 0;
}
static uint32_t op(void *h,uint8_t ep,uint8_t kind,uint16_t bytes){
 assert(h&&kind==1&&bytes==(ep==130?98*CAP:ep==2?196:3));return 0;
}
static uint32_t stop(void *h,uint8_t e){assert(h&&channel(e)>=0);return 0;}
static uint32_t flush(void *h,uint8_t e){assert(e&128);return stop(h,e);}
static uint32_t io(void *h,uint8_t e,uint8_t *p,uint32_t n){
 assert(h&&p&&channel(e)>=0&&n==(e==130?96*CAP:e==2?196:3));calls++;return err;
}
int main(void){
 Board b={.open=op,.tx=size,.send=io,.recv=io,.close=stop,.flush=flush};
 b.usb=b.pcd=&b;
 assert(allocate_audio(&b)&&total<=1024);
 Control *c=&b.ctl;configure(c,1);
 assert(!allocate_audio(&b)&&!submit(&b,129));
 for(int k=0;k<1000;k++){
   assert(change(c,3,1)==ACK&&change(c,4,1)==ACK);
   assert(submit(&b,130)&&!submit(&b,130)&&submit(&b,2)&&submit(&b,131));
   uint32_t old=b.token[1];
   assert(finish(&b,130,b.token[0],0)&&finish(&b,131,b.token[2],0));
   assert(change(c,4,0)==ACK&&change(c,4,1)==ACK&&submit(&b,2));
   assert(!finish(&b,2,old,192)&&finish(&b,2,b.token[1],192));
   assert(c->dev.q.oc==48);
   assert(change(c,3,0)==ACK&&change(c,4,0)==ACK&&!b.pending);
 }
 err=1;assert(change(c,3,1)==ACK&&!submit(&b,130)&&b.failed&&!b.pending);
 printf("%d channels: %d words, %u mock transfers, %zu bytes board state OK\n",CAP,total,calls,sizeof b);
}
