#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ep0.c"
#include "mocks.h"
static int statuses,halts,answer;
static int data(void *h,uint8_t *p,uint16_t n){assert(h&&(n==1||n==2));answer=p[0];return 0;}
static int status(void *h){assert(h);statuses++;return 0;}
static int halt(void *h,uint8_t ep){assert(h&&(ep==0||ep==128));halts++;return 0;}
int main(int argc,char **argv){
 EP0 e={.data=data,.status=status,.halt=halt};
 Gate *g=&e.g;Board *b=&g->a.board;
 g->context=b;g->quiet=quiet;g->cancel=cancel;g->a.rx_count=rx;
 b->usb=b;b->pcd=g;b->tx=fifo;b->send=b->recv=io;
 b->open=open_ep;b->close=close_ep;b->flush=flush_ep;
 uint8_t cfg[276]={9,2,94,0,2,1,0,128,250,IFACE(0,0,0,1),IFACE(1,0,2,3),
 7,5,1,2,64,0,0,7,5,129,2,64,0,0,53,36};
 uint8_t disk[40]={9,2,40,0,1,1};
 if(argc==2){
   FILE *f=fopen(argv[1],"rb");assert(f);
   assert(!fseek(f,0x49a90,SEEK_SET)&&fread(cfg,1,94,f)==94);
   assert(!fseek(f,0x4b3d8,SEEK_SET)&&fread(disk,1,40,f)==40);
   fclose(f);
   assert(disk[22]==8&&disk[28]==130&&disk[35]==2);
 }
 uint8_t q[]={1,11,1,0,3,0,0,0},get[]={129,10,0,0,3,0,1,0};
 assert(!ep0_claim(&e,disk,40)&&!ep0_claim(&e,cfg,94));
 assert(ep0_class(&e,b,q,0)==STOCK&&ep0_completion(&e,b,1,2)==NOT_AUDIO);
 Ports p;assert(extend_config(cfg,94,sizeof cfg,&p)==276);
 for(int i=94;i<276;i++){cfg[i]^=1;assert(!ep0_claim(&e,cfg,276));cfg[i]^=1;}
 assert(ep0_claim(&e,cfg,276));
 configure(&b->ctl,1);
 assert(ep0_class(&e,b,q,0)==CLASS_OK&&!statuses);
 assert(ep0_class(&e,b,get,0)==CLASS_OK&&answer==1);
 for(int i=0;i<2;i++){
   q[2]=0;cancel_status=0;
   assert(ep0_class(&e,b,q,1)==CLASS_BUSY);
   assert(ep0_poll(&e,2)==CLASS_BUSY);
   if(i)ep0_begin(&e);
   cancel_status=1;
   assert(ep0_poll(&e,3)==(i?STOCK:CLASS_OK));
   assert(ep0_poll(&e,4)==STOCK&&statuses==1);
   assert(ep0_class(&e,b,get,5)==CLASS_OK&&!answer);
   q[2]=1;assert(ep0_class(&e,b,q,6)==CLASS_OK);
 }
 q[2]=2;assert(ep0_class(&e,b,q,7)==CLASS_ERROR&&halts==2);
 q[4]=1;assert(ep0_class(&e,b,q,8)==STOCK);
 ep0_retire(&e);assert(!ep0_claim(&e,cfg,276));
 assert(ep0_completion(&e,b,1,2)==NOT_AUDIO&&ep0_poll(&e,10)==STOCK);
 printf("CAP=%d %s: configuration ownership, status suppression, setup preemption passed\n",CAP,argc==2?"4486":"fixture");
}
