#include "runtime.c"
#include <assert.h>
#include <stdio.h>

typedef struct {
 uint16_t cached;
 unsigned cursor;
 uint32_t memory[0x4000];
} SimulatedBus;

static void stock_write(SimulatedBus *bus,unsigned address,uint32_t value){
 if(bus->cached!=address)bus->cursor=address;
 bus->memory[bus->cursor++]=value;
 bus->cached=address+1;
}

static void read_payload(SimulatedBus *bus,unsigned index){
 bus->cursor=0x3d90+64*index;
 for(unsigned i=0;i<64;i++)assert(bus->memory[bus->cursor++]==0x123456);
}

int main(void){
 SimulatedBus bus={0};
 for(unsigned i=0;i<4;i++){
   bus.memory[0x3d83+i]=1;
   for(unsigned k=0;k<64;k++)bus.memory[0x3d90+64*i+k]=0x123456;
 }
 for(unsigned i=0;i<4;i++){
   read_payload(&bus,i);
   forget_dsp_write_address(&bus.cached);
   stock_write(&bus,0x3d83+i,0);
 }
 for(unsigned i=0;i<4;i++)assert(bus.memory[0x3d83+i]==0);
 for(unsigned i=0;i<256;i++)assert(bus.memory[0x3d90+i]==0x123456);
 stock_write(&bus,0x3d83,1);
 bus.memory[0x3d84]=1;
 read_payload(&bus,0);
 stock_write(&bus,0x3d84,0);
 assert(bus.memory[0x3d84]==1&&bus.memory[0x3dd0]==0);
 puts("DSP address invalidation prevents an acknowledgement from writing to sample RAM");
}
