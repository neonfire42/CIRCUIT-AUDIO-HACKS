/* Offline candidate: caller holds DSP task lock; no stock address phase.
 * Storage must be permanent, DMA-accessible SRAM, never stack or DTCM.
 * Quarantine on any failure after launch; no buffer reuse until reset.
 * GPIO command/data phase must already be established by caller. */
#include <stdint.h>
#include <stddef.h>
#define DXREG(a) (*(volatile const uint32_t *)(uintptr_t)(a))
typedef struct {
 _Alignas(32) uint8_t tx[160];
 _Alignas(32) uint8_t rx[160];
 unsigned quarantined;
} DxDma;
static int dx_handle(uintptr_t h,unsigned stream){
 if((h&3)||h<0x20000000u||h>0x20044e50u)return 0;
 uintptr_t d=DXREG(h);
 if((d&3)||!((d>=0x08010000u&&d<0x08080000u)||(d>=0x20000000u&&d<=0x20044e50u)))return 0;
 return DXREG(d)==stream;
}
static int dx_idle(void){return (DXREG(0x40003808u)&0x83u)==2u;}
static void dx_deselect(void){
 ((void(*)(unsigned))0x080291cbu)(0); ((void(*)(unsigned))0x080291a3u)(0);
}
static int dx_dma_payload(DxDma *d,const uint8_t *tx,uint8_t *rx,size_t n){
 unsigned mask,exception,priority;
 __asm__ volatile("mrs %0, primask\n mrs %1, ipsr\n mrs %2, basepri":"=r"(mask),"=r"(exception),"=r"(priority));
 if(mask||exception||priority||n!=129||d->quarantined||((uintptr_t)d&31))return 0;
 if((DXREG(0xe000ed14u)&(1u<<16))||!(DXREG(0x40023840u)&(1u<<14))||!dx_idle())return 0;
 uintptr_t iface=DXREG(0x20000320u);
 if((iface&3)||iface<0x20000000u||iface>0x20044e40u)return 0;
 volatile uint8_t *sem=(volatile uint8_t*)iface;
 if(!dx_handle(DXREG(iface+12),0x40026058u)||!dx_handle(DXREG(iface+16),0x40026070u)||
 DXREG(0x40026060u)!=0x4000380cu||DXREG(0x40026078u)!=0x4000380cu||
 (DXREG(0x40026058u)&~0x400u)!=0x10014u||(DXREG(0x40026070u)&~0x400u)!=0x10454u||
 DXREG(0x4002605cu)||DXREG(0x40026074u)||DXREG(0x40003800u)!=0x347u||DXREG(0x40003804u)!=0x1703u)return 0;
 for(unsigned i=0;i<129;i++){d->tx[i]=tx[i];d->rx[i]=0xff;}
 __asm__ volatile("cpsid i":::"memory");
 if(sem[0]!=1||sem[2]!=1||!dx_idle()){
 __asm__ volatile("cpsie i":::"memory");return 0;}
 ((void(*)(unsigned))0x080291b9u)(0);
 __asm__ volatile("dsb sy":::"memory");
 ((void(*)(uintptr_t,uint8_t*,uint8_t*,unsigned))0x080377adu)(iface,d->rx,d->tx,129);
 __asm__ volatile("cpsie i":::"memory");
 for(unsigned i=0;i<65536;i++)if(sem[0]==1&&sem[2]==1&&dx_idle()){
 __asm__ volatile("dsb sy":::"memory");dx_deselect();
 if(DXREG(0x4002605cu)||DXREG(0x40026074u))break;
 for(unsigned j=0;j<129;j++)rx[j]=d->rx[j];return 1;}
 /* Do not toggle chip select while DMA may still be active. */
 d->quarantined=1; __asm__ volatile("dmb sy":::"memory");return 0;
}
#undef DXREG
