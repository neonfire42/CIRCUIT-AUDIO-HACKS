#include <assert.h>
#include <stdint.h>
#include "../a16/timing_capture.h"
#include "stock_timer.h"
#define A17_CAPTURE_TARGET
#define A18_LOW_OVERHEAD
#define A19_SPI_DIAGNOSTIC
#define A20_FENCE_RECHECK
#define A21_PROGRESS_TIMEOUT
static uint32_t ticks(void);
#define CAPTURE_SYSTICK_VALUE ticks()
#define CAPTURE_SYSTICK_RELOAD 119999u
static int capture_spi2_idle(void){return 1;}
#include "../a16/target_spi.h"

static DspSpiRegisters regs;
static unsigned reads;
static int ready;
static uint32_t ticks(void){
 reads++;
 if(ready)regs.sr=DSP_SPI_RXNE|DSP_SPI_TXE;
 return 120000u-16000u*reads;
}
int main(void){
 CaptureTiming timing={0};
 CaptureSpi bus={.mmio={&regs,0},.timing=&timing,.period=120000};
 bus.poll.cycle_limit=15000;
 uint8_t tx[3]={0x40,0,0},rx[3];
 regs.sr=DSP_SPI_TXE;
 ready=1;
 /* The first byte must be written before any deadline check. */
 assert(spi_capture_exchange(&bus,tx,rx));
 assert(!timing.fault&&reads==1);
 timing=(CaptureTiming){0};
 ready=0;
 reads=0;
 regs.sr=DSP_SPI_BSY;
 assert(!spi_capture_exchange(&bus,tx,rx));
 assert(timing.fault==TIMING_SPI_DEADLINE&&timing.clock_start_ms==SPI_STAGE_REPLY);
 return 0;
}
