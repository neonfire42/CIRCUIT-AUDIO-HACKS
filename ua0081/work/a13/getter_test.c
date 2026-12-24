#include "runtime.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mocks.h"
static uint8_t cfg[125],ref[94];
static uint16_t length=94;
static unsigned calls;
static uint8_t *get(uint16_t *n){calls++;*n=length;return cfg;}
#include "getter_slot.h"
static int data(void *p,uint8_t *b,uint16_t n){(void)p;(void)b;(void)n;return 0;}
static int status(void *p){(void)p;return 0;}
static int halt(void *p,uint8_t ep){(void)p;(void)ep;return 0;}
static unsigned starts,resizes;
static int start_usb(void *usb){
 assert(usb);starts++;
 assert(resizes==(length==94));
 return 17;
}
static uint32_t resize(void *c,uint8_t ep,uint16_t words){
 assert(ep==2&&words==64&&length==94&&starts==1);
 resizes++;return fifo(c,ep,words);
}
int main(int argc,char **argv){
 assert(argc==2);
 FILE *f=fopen(argv[1],"rb");assert(f);
 assert(!fseek(f,0x49a90,0)&&fread(ref,1,94,f)==94);fclose(f);
 memcpy(cfg,ref,94);
 State s={0}; EP0 *e=&s.e.ep;Board *b=&e->g.a.board;
 uint16_t n=0;
 assert(full_speed_get(&n)==cfg&&n==94&&calls==1);
 assert(!prepare_capture(&s,get,ref));
 e->data=data;e->status=status;e->halt=halt;
 e->g.context=b;e->g.quiet=quiet;e->g.cancel=cancel;e->g.a.rx_count=rx;
 b->usb=b;b->pcd=b;b->tx=resize;b->open=open_ep;b->close=close_ep;
 b->flush=flush_ep;b->send=io;
 length=125;assert(route_start(&s,b,get,ref,start_usb)==17&&!e->owned&&!resizes);
 length=94;cfg[1]=7;
 assert(route_start(&s,b,get,ref,start_usb)==17&&e->owned&&starts==2&&resizes==1);
 assert(!prepare_capture(&s,get,ref));
 assert(full_speed_get(&n)==cfg&&n==94); state_binding=(uintptr_t)&s;
 assert(full_speed_get(&n)==s.config&&n==193);
 for(unsigned i=0;i<94;i++){
   cfg[i]^=128;
   assert(full_speed_get(&n)==cfg&&n==94);
   cfg[i]^=128;
 }
 for(unsigned i=0;i<193;i++)for(unsigned k=0;k<8;k++){
   s.config[i]^=1u<<k;
   assert(full_speed_get(&n)==cfg&&n==94&&!s.advertised);
   s.config[i]^=1u<<k;
 }
 puts("Rejected all 1544 single-bit descriptor faults");
 GetConfig slots[]={get,full_speed_get,get,get};
 for(unsigned i=0;i<4;i++){
   uint8_t *p=slots[i](&n);
   assert(p==(i==1?s.config:cfg)&&n==(i==1?193:94));
   if(i==2)p[1]=7;
   assert(s.config[1]==2);
 }
 for(unsigned status_bits=0;status_bits<8;status_bits+=2){
   unsigned speed=(status_bits==2||status_bits==6)?3:0;
   uint8_t *p=slots[speed!=0](&n);
   assert(p==(speed?s.config:cfg)&&n==(speed?193:94));
 }
 puts("Unbound fallback, bound signature and four speed encodings passed");
 for(unsigned i=0;i<1000;i++){
   cfg[1]=i%2?2:7;
   uint8_t *out=full_speed_get(&n);
   assert(out==s.config&&n==193&&out[1]==2);
   out[1]=2;assert(cfg[1]==(i%2?2:7));
 }
 length=125;assert(full_speed_get(&n)==cfg&&n==125);
 length=94;b->failed=1;assert(full_speed_get(&n)==cfg&&n==94);
 b->failed=0;engine_retire(&s.e);
 assert(full_speed_get(&n)==cfg&&n==94);
 puts("Getter preparation, 94 mutations, 1000 repeated requests, fallback and retirement passed");
}
