#include <assert.h>
#include "capture_platform.h"

int main(void){
 assert(capture_spi_idle(0x47,0x1703,2,0,0));
 assert(capture_spi_idle(0x47,0x1700,2,0,0));
 assert(!capture_spi_idle(0x47,0x1703,2,1,0));
 assert(!capture_spi_idle(0x47,0x1703,2,0,1));
 assert(!capture_spi_idle(0x47,0x1703,0x200,0,0));
 assert(!capture_spi_idle(0x47,0x1703,0x80,0,0));
 assert(!capture_spi_idle(0x47,0x0703,2,0,0));
 assert(!capture_spi_idle(0x47,0x1713,2,0,0));
 assert(!capture_spi_idle(0x47,0x17e3,2,0,0));
 assert(!capture_spi_idle(0x4f,0x1703,2,0,0));
 assert(capture_cycle_counter_available(1,UINT32_MAX,0));
 assert(!capture_cycle_counter_available(1,10,10));
 assert(!capture_cycle_counter_available(0,10,20));
 assert(!capture_cycle_counter_available((1u<<25)|1,10,20));
}
