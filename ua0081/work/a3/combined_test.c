#include "runtime.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
 assert(argc==2);
 State s={0};uint8_t cfg[125],saved[125];
 FILE *f=fopen(argv[1],"rb");assert(f);
 assert(!fseek(f,0x49a90,0)&&fread(cfg,1,94,f)==94);
 assert(!fseek(f,0x4b3d8+9,0)&&fread(cfg+94,1,31,f)==31);
 fclose(f);
 uint16_t len=94;
 assert(candidate_descriptor(&s,cfg,&len)==s.config&&len==193);
 const uint8_t *d=s.config;
 assert(d[2]==193&&d[3]==0&&d[4]==4);
 unsigned endpoints=0,interfaces=0;
 for(unsigned i=94;i<len;i+=d[i]){
   assert(d[i]>=2&&i+d[i]<=len);
   if(d[i+1]==4){
     assert(d[i]==9&&d[i+2]==(interfaces?3:2)&&d[i+3]==(interfaces==2));
     assert(d[i+4]==(interfaces==2));interfaces++;
   }
   if(d[i+1]==5){
     assert(d[i]==9&&d[i+2]==130&&d[i+3]==5&&d[i+4]==196&&!d[i+5]);
     endpoints++;
   }
 }
 assert(endpoints==1&&interfaces==3);
 Board *b=&s.e.ep.g.a.board;
 configure(&b->ctl,1);b->usb=b;
 uint8_t q[]={1,11,1,0,4,0,0,0},reply=0;
 assert(gated_setup(&s.e.ep.g,q,&reply,0)==STALL);
 assert(direct_irq(&s.e.ep.g,b,0,2)==NOT_AUDIO);
 assert(direct_irq(&s.e.ep.g,b,1,3)==NOT_AUDIO);
 assert(!submit(b,2)&&!submit(b,131));
 configure(&b->ctl,0);
 cfg[2]=125;cfg[4]=3;len=125;
 memcpy(saved,cfg,125);
 assert(candidate_descriptor(&s,cfg,&len)==cfg&&len==125&&!memcmp(cfg,saved,125));
 assert(cfg[94+19]==130&&cfg[94+26]==2);
 assert(!ep0_claim(&s.e.ep,cfg,len));
 puts("MIDI-only extension and composite storage passthrough OK");
}
