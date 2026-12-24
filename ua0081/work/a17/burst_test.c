#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../a16/dsp_wire_read.h"
enum {DSP_PACKED_WORDS=43};
#include "ring_layout.h"
#define BURST_HOST_TEST
#include "burst.h"
typedef struct {
 unsigned active,slot,next,count,fail,repeat;
 uint16_t cache;
 uint8_t data[129];
} Model;
static int begin(void *p){
 Model *m=p;assert(!m->active);m->active=1;m->next=99;return 1;
}
static int exchange(void *p,const uint8_t tx[3],uint8_t rx[3]){
 Model *m=p;assert(m->active);
 if(++m->count==m->fail)return 0;
 if(m->next==99){
   assert(tx[0]==0x80);
   m->next=((unsigned)tx[1]*256+tx[2])-slot_payload(m->slot);
   assert(m->next<43);memset(rx,0xdd,3);
 }else{
   assert(tx[0]==0x40&&!tx[1]&&!tx[2]&&m->next<43);
   memcpy(rx,m->data+3*m->next,3);
   if(!m->repeat)m->next++;
 }
 return 1;
}
static int end(void *p){
 Model *m=p;assert(m->active&&m->cache==UINT16_MAX);m->active=0;return m->fail!=45;
}
int main(void){
 Model m={0};
 DspWire w={&m,begin,exchange,end,&m.cache};
 uint8_t scratch[129],ref[129];
 for(unsigned n=0;n<1024;n++){
   assert(fread(m.data,1,129,stdin)==129);
   m.slot=n%DSP_CAPTURE_SLOTS;m.count=0;
   for(unsigned i=0;i<43;i++){
     uint32_t v;
     assert(dsp_read_packed_word(&w,slot_payload(m.slot)+i,&v));
     ref[3*i]=v>>16;ref[3*i+1]=v>>8;ref[3*i+2]=v;
   }
   assert(m.count==86);m.count=0;
   assert(read_slot_burst(&w,m.slot,scratch)&&m.count==44);
   assert(!memcmp(ref,scratch,129));
   int16_t pcm[64];
   assert(decode_burst_pcm(scratch,pcm));
   for(unsigned i=0;i<64;i++)assert((uint16_t)pcm[i]==((n*64+i)*31337u&65535u));
   scratch[128]=1;pcm[0]=123;
   assert(!decode_burst_pcm(scratch,pcm)&&pcm[0]==123);
 }
 assert(!read_slot_burst(&w,DSP_CAPTURE_SLOTS,scratch));
 for(m.fail=1;m.fail<=45;m.fail++){
   m.count=0;m.cache=0;
   assert(!read_slot_burst(&w,m.slot,scratch)&&!m.active);
 }
 m.fail=0;m.repeat=1;
 assert(!read_slot_burst(&w,m.slot,scratch)||memcmp(ref,scratch,129));
 puts("1024 blocks identical, 86 -> 44 exchanges, all injected failures rejected");
}
