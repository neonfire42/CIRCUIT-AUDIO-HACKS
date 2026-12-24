#pragma once
#include "dma_binding.h"
#include "dsp_spi_mmio.h"
#include "dsp_wire_read.h"
/* Offline binding of the existing GPIO sequence and bounded SPI poller.
 * Caller holds stock DSP task lock. No runtime installation here. */
typedef struct { DspSpiMmio mmio; DspSpiPoll poll; volatile uint16_t *cache; } DxControl;
static int dc_idle(void){
 volatile DspSpiRegisters *r=(volatile DspSpiRegisters*)0x40003800u;
 return r->cr1==0x347u && r->cr2==0x1703u && (r->sr&0x1fe3u)==2u;
}
static void dc_gpio(uintptr_t f){((void(*)(unsigned))f)(0);}
static int dc_begin(void *p){(void)p;if(!dc_idle())return 0;dc_gpio(0x08029191u);dc_gpio(0x080291b9u);return 1;}
static int dc_exchange(void *p,const uint8_t *t,uint8_t *r){DxControl *c=p;return dsp_spi_exchange3(&c->poll,t,r)==DSP_SPI_OK;}
static int dc_end(void *p){DxControl *c=p;int ok=dsp_spi_fence(&c->poll)==DSP_SPI_OK&&dc_idle();dc_gpio(0x080291cbu);dc_gpio(0x080291a3u);return ok;}
static int dc_word(void *p,const uint8_t *t,uint8_t *r){if(!dc_idle())return 0;dc_gpio(0x080291b9u);int ok=dc_exchange(p,t,r);return dc_end(p)&&ok;}
static int dc_read(void *p,unsigned a,uint32_t *v){DxControl *c=p;if(a!=DX_GATE&&a!=DX_SLOT&&a!=DX_STATUS&&a!=DX_MODE&&a!=DX_READY)return 0;DspWire w={p,dc_begin,dc_exchange,dc_end,c->cache};return dsp_read_packed_word(&w,a,v);}
static int dc_write(void *p,unsigned a,uint32_t v){DxControl *c=p;uint8_t cmd[3]={0,a>>8,a},data[3]={v>>16,v>>8,v},r[3];if(!((a==DX_GATE&&v==DX_ARM)||(a==DX_SLOT&&dx_slot_valid(v))||(a==DX_READY&&v==1)))return 0;*c->cache=UINT16_MAX;if(!dc_begin(p))return 0;int ok=dc_exchange(p,cmd,r);if(!dc_end(p)||!ok)return 0;return dc_word(p,data,r);}
static int dc_ack(void *p,uint32_t *v){uint8_t t[3]={0},r[3];if(!dc_word(p,t,r))return 0;*v=((uint32_t)r[0]<<16)|((uint32_t)r[1]<<8)|r[2];return 1;}
static int dc_phase(void *p){(void)p;return dc_idle();} /* DMA driver selects data phase itself. */
static int dc_bind(DxBinding *b,DxControl *c,DxDma *d,volatile uint16_t *cache){
 if(!b||!c||!d||!cache)return 0;
 c->mmio=(DspSpiMmio){(DspSpiRegisters*)0x40003800u,(volatile const uint32_t*)0xe0001004u};
 c->poll=dsp_mmio_poller(&c->mmio,18000,4096);c->cache=cache;
 b->dma=d;b->control=c;b->read=dc_read;b->write=dc_write;b->word=dc_word;b->ack=dc_ack;b->phase_ready=dc_phase;
 return dx_bind(b,cache);
}
