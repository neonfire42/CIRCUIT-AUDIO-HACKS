#include <stdio.h>
#include <assert.h>
#include "stream_control.c"
static unsigned active[256],fail;
static int act(void *unused,uint8_t ep,unsigned n){
 (void)unused;assert(ep==130||ep==2||ep==131);assert(!active[ep]);
 if(fail==ep)return 0;
 active[ep]=n;return 1;
}
static void end(void *unused,uint8_t ep){
 (void)unused;assert(active[ep]);active[ep]=0;
}
int main(void){
 Control c={.dev.ports={130,2,131},.open_iso=act,.drain_close=end};
 uint8_t r=0,q[]={1,11,1,0,3,0,0,0},g[]={129,10,0,0,3,0,1,0};
 uint8_t buf[98*CAP];int16_t pcm[32*CAP];
 for(unsigned i=0;i<32*CAP;i++)pcm[i]=(int16_t)(i+1);
 assert(setup_audio(&c,q,&r)==STALL);
 configure(&c,1);
 for(unsigned i=0;i<2;i++){q[4]=i;assert(setup_audio(&c,q,&r)==FORWARD);}
 q[4]=2;assert(setup_audio(&c,q,&r)==STALL);
 for(int j=0;j<1000;j++){
   q[4]=3;fail=130;assert(setup_audio(&c,q,&r)==STALL);
   fail=0;assert(setup_audio(&c,q,&r)==ACK&&active[130]==98*CAP);
   assert(setup_audio(&c,q,&r)==ACK);
   assert(setup_audio(&c,g,&r)==SEND&&r==1);
   unsigned t=c.epoch[0];
   assert(next_in(&c,130,t,buf,sizeof buf)==96*CAP);
   for(unsigned i=0;i<96*CAP;i++)assert(!buf[i]);
   for(int i=0;i<6;i++)assert(record32(&c.dev,pcm));
   q[4]=4;fail=131;assert(setup_audio(&c,q,&r)==STALL&&!active[2]&&active[130]);
   fail=0;assert(setup_audio(&c,q,&r)==ACK&&active[2]==196&&active[131]==3);
   unsigned u=c.epoch[1];
   assert(next_in(&c,130,t,buf,sizeof buf)==96*CAP&&buf[0]==1);
   assert(completed_out(&c,2,u,buf,192));
   assert(next_in(&c,131,u,buf,3)==3);
   q[2]=0;assert(setup_audio(&c,q,&r)==ACK&&active[130]&&!active[131]);
   q[2]=1;assert(setup_audio(&c,q,&r)==ACK);
   assert(!completed_out(&c,2,u,buf,192));
   configure(&c,0);assert(!active[130]&&!active[131]&&!active[2]);
   configure(&c,1);assert(!next_in(&c,130,t,buf,sizeof buf));
 }
 printf("%d-channel capture / stereo return: 1000 lifecycle tests passed\n",CAP);
}
