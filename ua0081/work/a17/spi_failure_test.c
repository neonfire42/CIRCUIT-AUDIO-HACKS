#include <assert.h>
#include "../a16/dsp_spi_poll.h"
#include "../a16/timing_capture.h"
#include "spi_failure.h"

int main(void){
 assert(spi_status_fault(DSP_SPI_OVR,2,1)==TIMING_SPI_OVERRUN);
 assert(spi_status_fault(DSP_SPI_MODF,2,1)==TIMING_SPI_MODE_FAULT);
 assert(spi_status_fault(DSP_SPI_FRE,2,1)==TIMING_SPI_FRAME_ERROR);
 assert(spi_status_fault(DSP_SPI_RXNE,2,2)==TIMING_SPI_UNEXPECTED);
 assert(!spi_status_fault(DSP_SPI_RXNE,2,1));
 assert(!spi_status_fault(DSP_SPI_BSY|DSP_SPI_TXE,0,0));
 CaptureTiming timing={0};
 record_spi_failure(&timing,TIMING_SPI_DEADLINE,SPI_STAGE_REPLY,DSP_SPI_BSY,3,2);
 record_spi_failure(&timing,TIMING_SPI_FENCE_DEADLINE,SPI_STAGE_FENCE,0,0,0);
 assert(timing.fault==TIMING_SPI_DEADLINE&&timing.clock_start==DSP_SPI_BSY);
 assert(timing.clock_start_ms==(SPI_STAGE_REPLY|(3u<<8)|(2u<<16)));
}
