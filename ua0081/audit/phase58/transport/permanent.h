#pragma once
#include "control.h"
/* Separate prefix below UA0077 state; MSP must be lowered before use. */
#define DX_RAM_BASE 0x2004d7a0u
#define DX_RAM_END  0x2004dbb0u
#define DX_RAM_MAGIC 0x44585231u
typedef struct {
 DxDma dma;
 DxBinding binding;
 DxControl control;
 uint8_t tx[DX_BYTES],rx[DX_BYTES];
 uint32_t magic;
 unsigned capture_deferrals;
} DxPermanent;
_Static_assert(_Alignof(DxPermanent)==32,"alignment");
_Static_assert(offsetof(DxPermanent,dma)==0,"DMA base");
_Static_assert(offsetof(DxDma,rx)==160,"RX offset");
_Static_assert(sizeof(DxPermanent)<=DX_RAM_END-DX_RAM_BASE,"reservation overflow");
_Static_assert(!(DX_RAM_BASE&31),"base alignment");
static inline DxPermanent *dx_storage(void){return (DxPermanent *)(uintptr_t)DX_RAM_BASE;}
/* Only call after boot prefix claim, once per reset, before worker launch.
 * Never clear quarantine here or on USB reopen. */
static inline int dx_storage_bind(volatile uint16_t *cache){
 DxPermanent *s=dx_storage();
 if(s->magic||s->dma.quarantined||s->binding.bus.quarantined)return 0;
 if(!dc_bind(&s->binding,&s->control,&s->dma,cache))return 0;
 s->magic=DX_RAM_MAGIC;return 1;
}
static inline int dx_storage_run(unsigned slot){
 DxPermanent *s=dx_storage();
 if(s->magic!=DX_RAM_MAGIC)return 0;
 return dx_run(&s->binding,slot,s->tx,s->rx);
}
