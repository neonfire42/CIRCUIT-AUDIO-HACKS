/* Worker runs under stock DSP task semaphore, after boot-ready and probe.
 * Binding writes only reserved ARM SRAM. No DSP command is issued here.
 * Do not activate the candidate transport until the DSP image is verified. */
#include "../dx/permanent.h"
__attribute__((noinline)) static void dx_worker_prepare(State *s){
 if(!s->main_loaded || s->w.probe!=DSP_PROBE_DONE || !s->play.queue.active || !s->w.feed.engine || s->w.phase!=STREAM || s->workload) return;
 DxPermanent *d=dx_storage();
 if(d->magic || d->dma.quarantined || d->binding.bus.quarantined) return;
 (void)dx_storage_bind(DSP_WRITE_ADDRESS_4486);
}
/* Only inspect prefix after boot claim. Quarantine survives USB lifecycle. */
static int dx_poisoned(State *s){
 (void)s;
 if(*BOOT_LATCH!=REGION_ADDR)return 0;
 volatile DxPermanent *d=dx_storage();
 return d->magic==DX_RAM_MAGIC && (d->dma.quarantined||d->binding.bus.quarantined);
}
#include "playback_reserve.h"
#include "scheduler.h"
_Static_assert(DSP_CAPTURE_SLOTS==26,"duplex ring layout");
static int dx_cap_live(State *s,unsigned epoch){
 Feed *f=&s->w.feed; Control *c=&s->e.ep.g.a.board.ctl;
 return s->w.phase==STREAM&&!f->halt&&active_capture(f)&&
        s->w.epoch==epoch&&c->epoch[0]==epoch&&c->dev.q.ic<=N-32;
}
static int dx_cap_reserve(void *ctx,CaptureReservation *r){
 State *s=ctx; Feed *f=&s->w.feed; uint32_t v;
 f->lock(f->ctx); unsigned epoch=s->w.epoch;
 int live=dx_cap_live(s,epoch); f->unlock(f->ctx);
 if(!live||f->slot>=DSP_CAPTURE_SLOTS)return 0;
 if(!f->read24(f->ctx,slot_ready(f->slot),&v)||v>1){
   dx_storage()->dma.quarantined=1;return 0;
 }
 if(!v)return 0;
 *r=(CaptureReservation){slot_payload(f->slot),epoch};return 1;
}
static int dx_cap_transfer(void *ctx,unsigned slot,const uint8_t *tx,uint8_t *rx){
 (void)ctx; return dx_run(&dx_storage()->binding,slot,tx,rx);
}
static int dx_cap_retire(void *ctx,const CaptureReservation *r){
 State *s=ctx; Feed *f=&s->w.feed;
 if(f->slot>=DSP_CAPTURE_SLOTS||slot_payload(f->slot)!=r->slot)return 0;
 f->lock(f->ctx);int live=dx_cap_live(s,r->epoch);f->unlock(f->ctx);
 if(!live||!f->ack(f->ctx,slot_ready(f->slot)))return 0;
 f->slot=(f->slot+1)%DSP_CAPTURE_SLOTS;return 1;
}
static int dx_cap_publish(void *ctx,const CaptureReservation *r,const uint8_t *rx){
 State *s=ctx; Feed *f=&s->w.feed;Control *c=&s->e.ep.g.a.board.ctl;
 for(unsigned i=0;i<64;i++)f->pcm[i]=(int16_t)((rx[2*i]<<8)|rx[2*i+1]);
 f->lock(f->ctx);int ok=dx_cap_live(s,r->epoch)&&record32(&c->dev,f->pcm);f->unlock(f->ctx);
 if(ok)f->blocks++;else f->discarded++;return ok;
}
static void dx_cap_cancel(void *ctx,const CaptureReservation *r){(void)ctx;(void)r;}
static void dx_cap_poison(void *ctx){
 State *s=ctx;dx_storage()->dma.quarantined=1;dx_storage()->binding.bus.quarantined=1;
 s->w.feed.halt=1;s->pump.stream.failed=1;
}
/* Automatic duplex admission; clean refusal uses existing service. */
__attribute__((used,noinline)) static int dx_worker_combined(State *s){
 DxPermanent *d=dx_storage();
 if(dx_poisoned(s))return -1;
 if(s->workload||!s->play.queue.active||!s->w.feed.engine||s->w.phase!=STREAM||!s->pump.stream.running||s->pump.applied!=s->play.queue.generation||((volatile DxPermanent *)d)->magic!=DX_RAM_MAGIC)return 0;
 DxScheduler q={s,dx_cap_reserve,dx_cap_transfer,dx_cap_retire,dx_cap_publish,dx_cap_cancel,dx_cap_poison,0};
 int result=dx_schedule(&q,&s->play.queue,d->tx,d->rx);
 if(dx_poisoned(s)){dx_cap_poison(s);return -1;}
 if(result==1){s->sent_blocks++;d->capture_deferrals=0;}
 return result;
}

/* Prefer capture when the host-side buffer is low, but never defer
 * playback twice in succession. Only defer steady-state playback;
 * lifecycle and priming continue through the original worker. */
static int dx_defer_playback(State *s){
 DxPermanent *d=dx_storage();
 if(d->magic!=DX_RAM_MAGIC)return 0;
 Playback *p=&s->play.queue;
 unsigned fill=PB_LOAD(p->head)-PB_LOAD(p->tail);
 unsigned low=PB_LOAD(s->e.ep.g.a.board.ctl.dev.q.ic);
 if(s->workload||!p->active||!p->primed||!s->pump.stream.running||
    s->pump.applied!=PB_LOAD(p->generation)||s->pump.stream.failed||
    !dx_cap_live(s,s->w.epoch)||fill>=PB_CAP-PB_PRIME/2||
    low>=AUDIO_LOW_WATERMARK||d->capture_deferrals){
   d->capture_deferrals=0;return 0;
 }
 d->capture_deferrals=1;return 1;
}

/* A bypass has no error-return contract: do not fabricate completion or
 * return into a stock busy-wait. Escalate to system reset instead. */
__attribute__((noreturn,noinline)) static void dx_bypass_reset(void){
 __asm__ volatile("dsb sy":::"memory");
 volatile uint32_t *aircr=(volatile uint32_t*)0xe000ed0cu;
 *aircr=0x05fa0004u|(*aircr&0x700u);
 __asm__ volatile("dsb sy":::"memory");
 for(;;)__asm__ volatile("nop");
}
/* Shared DMA entry: descriptor -> stream address. Preserve stock ABI.
 * Completion routines are not redirected. */
__attribute__((naked,noinline)) static unsigned dx_stock_dma(void *d,void *b,unsigned n,unsigned mode){
 __asm volatile("push {r4,r5,r6}\n ldr r0,[r0]\n movw r12,#0xc077\n movt r12,#0x0801\n bx r12");
}
__attribute__((used,noinline)) unsigned dx_guard_dma(void *d,void *b,unsigned n,unsigned mode){
 if(dx_poisoned(0) && d){
  uintptr_t stream=**(const uintptr_t *const *)d;
  if(stream==0x40026058u || stream==0x40026070u)dx_bypass_reset();
 }
 return dx_stock_dma(d,b,n,mode);
}

/* Stock polled full-duplex SPI entry: same two-level descriptor as DMA.
 * No fabricated RX bytes, and no change to non-SPI2 transfers. */
__attribute__((naked,noinline)) static void dx_stock_spi(void *d,const void *tx,void *rx,unsigned n){
 __asm volatile("push {r4,r5,r6,r7}\n movs r4,#0\n movw r12,#0x7965\n movt r12,#0x0803\n bx r12");
}
__attribute__((used,noinline)) void dx_guard_spi(void *d,const void *tx,void *rx,unsigned n){
 if(dx_poisoned(0) && d && **(const uintptr_t *const *)d==0x40003800u)dx_bypass_reset();
 dx_stock_spi(d,tx,rx,n);
}

/* Configuration entries use the same descriptor chain as polled SPI. */
static int dx_spi_blocked(void *d){
 return dx_poisoned(0)&&d&&**(const uintptr_t *const *)d==0x40003800u;
}
__attribute__((naked,noinline)) static void dx_stock_init(void *d){
 __asm volatile("push {r3,r4,r5,lr}\n mov r4,r0\n movw r12,#0x785d\n movt r12,#0x0803\n bx r12");
}
__attribute__((used,noinline)) void dx_guard_init(void *d){
 if(dx_spi_blocked(d))dx_bypass_reset();
 dx_stock_init(d);
}
__attribute__((naked,noinline)) static void dx_stock_config(void *d,unsigned v){
 __asm volatile("ldr r0,[r0]\n ldr r0,[r0]\n movw r12,#0x79a5\n movt r12,#0x0803\n bx r12");
}
__attribute__((used,noinline)) void dx_guard_config(void *d,unsigned v){
 if(dx_spi_blocked(d))dx_bypass_reset();
 dx_stock_config(d,v);
}
__attribute__((naked,noinline)) static void dx_stock_control(void *d,unsigned v){
 __asm volatile("push {r4,r5}\n ldr r2,[r0]\n movw r12,#0x79b5\n movt r12,#0x0803\n bx r12");
}
__attribute__((used,noinline)) void dx_guard_control(void *d,unsigned v){
 if(dx_spi_blocked(d))dx_bypass_reset();
 dx_stock_control(d,v);
}
