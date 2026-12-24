#include "dsp_spi_mmio.h"
#include "dsp_wire_read.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
 uint8_t rx[3],tx[3];
 unsigned sent,received,polls,tail_polls;
 uint32_t time,forced_status;
 int frozen,blocked,stall_after_first;
} MockSpi;

static uint32_t cycles(void *ctx){
 MockSpi *m=ctx;
#ifdef A18_LOW_OVERHEAD
 return m->time;
#else
 return m->frozen?m->time:m->time++;
#endif
}
static uint32_t status(void *ctx){
 MockSpi *m=ctx;
 m->polls++;
#ifdef A18_LOW_OVERHEAD
 if(!m->frozen)m->time++;
#endif
 if(m->forced_status)return m->forced_status;
 if(m->blocked||(m->stall_after_first&&m->sent))return DSP_SPI_BSY;
 if(m->tail_polls){m->tail_polls--;return DSP_SPI_BSY;}
 return (m->sent<3?DSP_SPI_TXE:0)|(m->sent>m->received?DSP_SPI_RXNE:0);
}
static uint8_t receive(void *ctx){
 MockSpi *m=ctx;
 assert(m->received<m->sent);
 return m->rx[m->received++];
}
static void transmit(void *ctx,uint8_t value){
 MockSpi *m=ctx;
 assert(m->sent<3);
 m->tx[m->sent++]=value;
}

typedef struct {
 MockSpi spi;
 DspSpiPoll poll;
 uint16_t cache;
 unsigned exchanges,closed;
 int fail_reply;
} WireTest;

static int begin_wire(void *ctx){
 WireTest *w=ctx;
 return dsp_spi_fence(&w->poll)==DSP_SPI_OK;
}
static int exchange_wire(void *ctx,const uint8_t tx[3],uint8_t rx[3]){
 WireTest *w=ctx;
 unsigned part=w->exchanges++;
 assert(part<=1);
 w->spi=(MockSpi){.rx={0x12,0x34,0x56},.stall_after_first=part&&w->fail_reply};
 DspSpiResult result=dsp_spi_exchange3(&w->poll,tx,rx);
 if(part==0)assert(!memcmp(w->spi.tx,(uint8_t[]){0x80,0x34,0x42},3));
 else if(result==DSP_SPI_OK)assert(!memcmp(w->spi.tx,(uint8_t[]){0x40,0,0},3));
 return result==DSP_SPI_OK;
}
static int end_wire(void *ctx){
 WireTest *w=ctx;
 assert(w->cache==UINT16_MAX);
 w->closed++;
 /* A stalled mock remains busy. Return failure to the wire caller so it
    cannot publish a sample. The real adapter still needs stock recovery. */
 return dsp_spi_fence(&w->poll)==DSP_SPI_OK;
}

int main(void){
 assert(dsp_spi_compatible(0x47,0x1700));
 assert(!dsp_spi_compatible(0x5f,0x1700));
 assert(!dsp_spi_compatible(0xc7,0x1700));
 assert(!dsp_spi_compatible(0x47,0x0700));
 assert(!dsp_spi_compatible(0x47,0x1701));
 DspSpiRegisters registers={.cr1=0x47,.cr2=0x1700,.sr=DSP_SPI_TXE,.dr=0xaabbccdd};
 uint32_t fake_cycles=97;
 DspSpiMmio mmio={.registers=&registers,.cycle_counter=&fake_cycles};
 DspSpiPoll mmio_poll=dsp_mmio_poller(&mmio,32,64);
 assert(mmio_poll.status(mmio_poll.context)==DSP_SPI_TXE&&mmio_poll.cycles(mmio_poll.context)==97);
 mmio_poll.transmit(mmio_poll.context,0x80);
 assert(registers.dr==0xaabbcc80&&mmio_poll.receive(mmio_poll.context)==0x80);
 MockSpi m={.rx={0x12,0x34,0x56},.time=UINT32_MAX-2};
 DspSpiPoll spi={.context=&m,.status=status,.receive=receive,.transmit=transmit,
                 .cycles=cycles,.cycle_limit=32,.poll_limit=64};
 const uint8_t command[3]={0x80,0x34,0x42};
 uint8_t received[3]={0};
 assert(dsp_spi_exchange3(&spi,command,received)==DSP_SPI_OK);
 assert(m.sent==3&&m.received==3&&!memcmp(m.tx,command,3)&&!memcmp(m.rx,received,3));
 m.tail_polls=3;m.polls=0;
 assert(dsp_spi_fence(&spi)==DSP_SPI_OK&&m.polls==4);

 m=(MockSpi){.blocked=1,.time=UINT32_MAX-2};
 assert(dsp_spi_exchange3(&spi,command,received)==DSP_SPI_TIMEOUT);
#ifdef A18_LOW_OVERHEAD
 assert(m.polls==32&&!m.sent&&!m.received);
#else
 assert(m.polls==31&&!m.sent&&!m.received);
#endif
 m=(MockSpi){.stall_after_first=1};
 assert(dsp_spi_exchange3(&spi,command,received)==DSP_SPI_TIMEOUT);
 assert(m.sent==1&&!m.received&&m.tx[0]==command[0]);
 assert(dsp_spi_fence(&spi)==DSP_SPI_TIMEOUT);
 m=(MockSpi){.blocked=1,.frozen=1};
 assert(dsp_spi_fence(&spi)==DSP_SPI_TIMEOUT&&m.polls==spi.poll_limit);
 m=(MockSpi){.forced_status=DSP_SPI_RXNE|DSP_SPI_TXE};
 assert(dsp_spi_exchange3(&spi,command,received)==DSP_SPI_UNEXPECTED_RX&&!m.sent&&!m.received);
 assert(dsp_spi_fence(&spi)==DSP_SPI_UNEXPECTED_RX);
 m=(MockSpi){.forced_status=DSP_SPI_OVR|DSP_SPI_TXE};
 assert(dsp_spi_exchange3(&spi,command,received)==DSP_SPI_FAULT&&!m.sent);
 assert(dsp_spi_fence(&spi)==DSP_SPI_FAULT);
#ifdef A20_FENCE_RECHECK
 /* Busy during the budget, idle at the final sample. */
 uint8_t recovered=0;
 spi.poll_limit=32;
 m=(MockSpi){.tail_polls=32};
 assert(dsp_spi_fence_recheck(&spi,&recovered)==DSP_SPI_OK&&m.polls==33&&recovered==1);
 m=(MockSpi){.blocked=1};
 assert(dsp_spi_fence_recheck(&spi,&recovered)==DSP_SPI_TIMEOUT&&recovered==1);
 m=(MockSpi){.tail_polls=32,.sent=1};
 assert(dsp_spi_fence_recheck(&spi,&recovered)==DSP_SPI_UNEXPECTED_RX&&recovered==1);
 m=(MockSpi){.forced_status=DSP_SPI_OVR};
 assert(dsp_spi_fence_recheck(&spi,&recovered)==DSP_SPI_FAULT&&recovered==1);
 m=(MockSpi){.forced_status=DSP_SPI_TXE|0x200};
 assert(dsp_spi_fence_recheck(&spi,&recovered)==DSP_SPI_TIMEOUT&&recovered==1);
 spi.poll_limit=64;
#endif
 WireTest w={.poll=spi,.cache=0x3442};
 w.poll.context=&w.spi;
 DspWire wire={.context=&w,.begin=begin_wire,.exchange3=exchange_wire,
               .end=end_wire,.write_cache=&w.cache};
 uint32_t word=0;
 assert(dsp_read_packed_word(&wire,0x3442,&word)&&word==0x123456&&w.exchanges==2&&w.closed==1);
 w.spi=(MockSpi){0};w.exchanges=0;w.closed=0;w.fail_reply=1;word=0xaabbcc;
 assert(!dsp_read_packed_word(&wire,0x3442,&word)&&word==0xaabbcc&&w.exchanges==2&&w.closed==1);
 puts("SPI byte order, receive threshold, idle fence, cycle wrap and timeout tests passed");
}
