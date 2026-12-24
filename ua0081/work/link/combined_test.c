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
 assert(candidate_descriptor(&s,cfg,&len)==s.config&&len==276);
 cfg[2]=125;cfg[4]=3;len=125;
 memcpy(saved,cfg,125);
 assert(candidate_descriptor(&s,cfg,&len)==cfg&&len==125&&!memcmp(cfg,saved,125));
 assert(cfg[94+19]==130&&cfg[94+26]==2);
 assert(!ep0_claim(&s.e.ep,cfg,len));
 puts("MIDI-only extension and composite storage passthrough OK");
}
