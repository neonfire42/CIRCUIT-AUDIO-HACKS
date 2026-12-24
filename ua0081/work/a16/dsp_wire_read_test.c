#include "dsp_wire_read.h"
#include <assert.h>
#include <stdio.h>

enum { BEGIN_FAIL=1, ADDRESS_FAIL, REPLY_FAIL, END_FAIL };

typedef struct {
 unsigned address,phase,fail,clocks;
 uint16_t cached_address;
} Bus;

static int begin(void *ctx){
 Bus *bus=ctx;
 assert(bus->phase==0);
 if(bus->fail==BEGIN_FAIL)return 0;
 bus->phase=1;return 1;
}

static int exchange(void *ctx,const uint8_t tx[3],uint8_t rx[3]){
 Bus *bus=ctx;
 if(bus->phase==1){
   assert(tx[0]==0x80&&((unsigned)tx[1]<<8|tx[2])==bus->address);
   bus->phase=2;bus->clocks+=24;
   rx[0]=0xde;rx[1]=0xad;rx[2]=0xbe;
   return bus->fail!=ADDRESS_FAIL;
 }
 assert(bus->phase==2&&tx[0]==0x40&&!tx[1]&&!tx[2]);
 bus->phase=3;bus->clocks+=24;
 uint32_t value=bus->address*499u&0xffffff;
 rx[0]=(uint8_t)(value>>16);rx[1]=(uint8_t)(value>>8);rx[2]=(uint8_t)value;
 return bus->fail!=REPLY_FAIL;
}

static int end(void *ctx){
 Bus *bus=ctx;
 assert(bus->cached_address==UINT16_MAX);
 assert(bus->phase==(bus->fail==ADDRESS_FAIL?2:3));
 bus->phase=0;return bus->fail!=END_FAIL;
}

int main(void){
 Bus bus={0};
 DspWire wire={.context=&bus,.begin=begin,.exchange3=exchange,.end=end,.write_cache=&bus.cached_address};
 unsigned valid=0;
 for(unsigned address=0;address<65536;address++){
   bus=(Bus){.address=address,.cached_address=0x4321};
   uint32_t word=0xdeadbeef;
   int allowed=(0x3400<=address&&address<0x37f4)||(0x3d80<=address&&address<0x3e90);
   assert(dsp_read_packed_word(&wire,address,&word)==allowed);
   assert(!bus.phase&&bus.clocks==(allowed?48u:0u));
   assert(word==(allowed?(address*499u&0xffffff):0xdeadbeef));
   assert(bus.cached_address==(allowed?UINT16_MAX:0x4321));
   valid+=allowed;
 }
 assert(valid==1284);
 for(unsigned fail=BEGIN_FAIL;fail<=END_FAIL;fail++){
   bus=(Bus){.address=0x3400,.fail=fail,.cached_address=0x4321};
   uint32_t word=0xdeadbeef;
   assert(!dsp_read_packed_word(&wire,bus.address,&word)&&word==0xdeadbeef&&!bus.phase);
   assert(bus.clocks==(fail==BEGIN_FAIL?0:fail==ADDRESS_FAIL?24:48));
   assert(bus.cached_address==(fail==BEGIN_FAIL?0x4321:UINT16_MAX));
 }
 puts("Stock wire commands, permitted ranges, read byte order and cache cleanup passed");
}
