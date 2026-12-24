/* Offline candidate binding. No startup writes or live callbacks installed. */
#include "service.c"
typedef struct { volatile uint32_t head_guard; Engine e; uint32_t signatures[2]; Worker w; volatile uint32_t barrier[15]; _Alignas(4) uint8_t config[193]; uint8_t advertised,main_loaded,saved_mask; } State;
const unsigned state_bytes=sizeof(State);
/* Publish the extended descriptor only for a confirmed MIDI-only template.
   A shared storage interface on EP2 must keep its original descriptor. */
const uint8_t *candidate_descriptor(State *s,const uint8_t *stock,uint16_t *len){
 if(!s||!stock||!len||*len!=94||stock[4]!=2)return stock;
 for(unsigned i=0;i<94;i++)s->config[i]=stock[i];
 Ports p;
 unsigned n=extend_config(s->config,94,sizeof s->config,&p);
 if(!n||!matches(s->config,n))return stock;
 *len=(uint16_t)n;
 return s->config;
}

/* Serialized reset-time preparation. The stock getter shares a writable
   type byte across normal and other-speed requests. Verify every other byte. */
typedef uint8_t *(*GetConfig)(uint16_t *);
static int stock_midi(const uint8_t *p,unsigned n,const uint8_t *reference){
 if(!p||!reference||n!=94||(p[1]!=2&&p[1]!=7))return 0;
 for(unsigned i=0;i<94;i++)if(i!=1&&p[i]!=reference[i])return 0;
 return 1;
}
static int exact_config(const uint8_t *p,const uint8_t *ref){
 if(!p||!ref)return 0;
 for(unsigned i=0;i<94;i++){
    uint8_t expected=i==2?193:i==4?4:ref[i];
    if(p[i]!=expected)return 0;
 }
 for(unsigned i=0;i<sizeof extension;i++)if(p[i+94]!=extension[i])return 0;
 return 1;
}
int prepare_capture(State *s,GetConfig get,const uint8_t *reference){
 if(!s||!get||s->e.ep.owned||s->e.ep.g.a.board.failed)return 0;
 uint16_t n=0;
 uint8_t *p=get(&n);
 if(!stock_midi(p,n,reference))return 0;
 if(candidate_descriptor(s,reference,&n)!=s->config)return 0;
 return ep0_claim(&s->e.ep,s->config,n);
}
/* Only for the full-speed configuration slot. The stock caller writes
   byte 1 on return. Preserve a stable buffer until EP0 transfer completes.
   Mode changes require retirement and fresh preparation before enumeration. */
uint8_t *capture_get(State *s,GetConfig get,const uint8_t *reference,uint16_t *n){
 if(!n||!get)return 0;
 uint8_t *p=get(n);
 if(s&&!s->e.ep.g.a.board.ctl.configured)s->advertised=0;
 if(!s||!s->e.ep.owned||s->e.ep.g.a.board.failed||
    !stock_midi(p,*n,reference)||!exact_config(s->config,reference))return p;
 s->advertised=1;
 *n=sizeof s->config;
 return s->config;
}
/* The stock composite builder completes before this call, and the USB
   controller has not been connected yet. Never reuse an active session. */
typedef int (*UsbStart)(void *);
int route_start(State *s,void *usb,GetConfig get,const uint8_t *ref,UsbStart stock){
 if(s&&usb&&s->e.ep.g.a.board.usb==usb){
   if(s->e.ep.owned){
     s->advertised=0;
     ep0_retire(&s->e.ep);
   }else if(!s->e.ep.g.a.board.failed){
     prepare_capture(s,get,ref);
   }
 }
 return stock(usb);
}
#ifdef TARGET_4486
#include "getter_slot.h"
#endif
#include "class_route.h"
#include "worker_route.h"

#ifdef TARGET_4486
/* Caller must own zeroed memory and run before peripheral initialization.
   Keep the worker offline until the DSP loader and service are connected. */
int initialize_capture4486(State *s,void *usb,void *pcd,
 int (*drained)(void*,uint8_t)){
 if(!s||s->e.ep.owned||s->w.feed.engine||
    (uintptr_t)pcd!=0x20004d44u)return 0;
 if(!bind_engine(&s->e,usb,pcd,drained))return 0;
 attach_worker(&s->w,&s->e,s,usb_enter4486,usb_leave4486);
 s->signatures[0]=route_signature(s);
 s->signatures[1]=~s->signatures[0];
 return 1;
}
/* Candidate endpoint fence for the synchronous OTG interrupt path only.
   No software queue is assumed. Do not use for a cold controller reclaim. */
static int in_idle4486(void *base,uint8_t ep){
 unsigned exception;
 __asm__ volatile("mrs %0, ipsr":"=r"(exception));
 if(exception!=93||ep!=130||(uintptr_t)base!=0x40040000u)return -1;
 for(unsigned pass=0;pass<2;pass++){
   __asm__ volatile("dsb sy":::"memory");
   if((otg_read(base,0x940)&ENABLE)||pending_endpoint_interrupts(ep,otg_read(base,0x948))||
      (otg_read(base,0x818)&4u)||(otg_read(base,RESETCTL)&0x30u))return 0;
 }
 return 1;
}
/* The class table and active configuration are now populated. Validate
   controller and composite owner before dereferencing the stock getter. */
int usb_start4486(void *usb){
 State *s=bound_state();
 uintptr_t u=(uintptr_t)usb;
 void *pcd=(void*)0x20004d44u;
 UsbStart start=(UsbStart)0x08037f27u;
 if(!s||u<0x20000000u||u>0x20044e58u-0x2a8u||(u&3)||
    *(volatile uintptr_t*)0x20005144u!=u||
    *(volatile uintptr_t*)(u+0x298u)!=(uintptr_t)pcd||
    *(volatile uintptr_t*)(u+0x28cu)!=0x0805a4bcu||
    *(volatile uintptr_t*)0x20006a14u!=0x200000ccu||
    *(volatile uintptr_t*)0x200000d0u!=u)return start(usb);
 if(!s->w.feed.engine&&!initialize_capture4486(s,usb,pcd,in_idle4486))
   return start(usb);
 return route_start(s,usb,(GetConfig)0x080228f9u,(const uint8_t*)0x08059a90u,start);
}
#endif

/* Diagnostic snapshot for the combined image. Individual counters can
   advance between reads. No peripheral IO, queue changes or SPI calls. */
unsigned audio_status(const volatile State *s,uint8_t *p){
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=83;p[5]=7;
 unsigned flags=0;
 if(s){
   const volatile Board *b=&s->e.ep.g.a.board;
   flags=1u|((!!s->advertised)<<1)|((!!s->main_loaded)<<2)|
     ((!!b->ctl.configured)<<3)|((!!b->ctl.dev.rec)<<4)|
     ((!!b->failed)<<5)|((!!s->e.ep.g.suspended)<<6);
 }
 p[6]=flags;p[7]=s?(s->w.phase&127):127;
 unsigned n=8;
 for(unsigned i=0;i<5;i++){
   uint32_t v=0;
   if(s)switch(i){
    case 0:v=s->w.feed.blocks;break;
    case 1:v=s->e.ep.g.a.board.serial;break;
    case 2:v=s->w.late;break;
    case 3:v=s->w.feed.discarded;break;
    case 4:v=s->e.ep.g.a.board.ctl.dev.q.ic;break;
   }
   for(unsigned k=0;k<5;k++){p[n++]=v&127;v>>=7;}
 }
 p[n++]=s?(s->w.spi_mode&127):0;
#ifdef TARGET_4486
 p[n++]=state_binding==REGION_ADDR?region_reason(*BOOT_LATCH,s!=0):0;
#else
 p[n++]=s?6:0;
#endif
 p[n++]=s?(s->w.probe&127):0;
 uint32_t faults=s?__atomic_load_n(&s->e.ep.g.a.board.first_faults,__ATOMIC_RELAXED):0;
 for(unsigned shift=0;shift<24;shift+=8)p[n++]=(faults>>shift)&127;
 uint32_t metrics[]={s?s->e.ep.g.a.board.ctl.dev.q.missing_frames:0,s?s->w.max_service_gap_ms:0,
                     s?s->w.gap_capture_ms:0,s?s->w.gap_stock_ms:0};
 for(unsigned i=0;i<sizeof metrics/sizeof *metrics;i++)
   for(unsigned j=0;j<5;j++){p[n++]=metrics[i]&127;metrics[i]>>=7;}
 p[n++]=247;return n;
}
int request_reference(State *s){
 if(!s||!s->advertised||!s->e.ep.owned||s->e.ep.g.suspended||s->e.ep.g.stopping)return 0;
 Board *b=&s->e.ep.g.a.board;
 if(b->failed||!b->ctl.configured||!b->ctl.dev.rec||b->ctl.dev.tone_ms)return 0;
 set_tone(&b->ctl.dev,250);
 return 1;
}
#ifdef TARGET_4486
unsigned status4486(uint8_t *p,unsigned command){
 State *s=bound_state();
 if(command==84){
   uint32_t mask;
   __asm__ volatile("mrs %0, primask\n\tcpsid i":"=r"(mask)::"memory");
   int ok=request_reference(s);
   __asm__ volatile("msr primask, %0"::"r"(mask):"memory");
   p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=84;p[5]=ok;p[6]=247;
   return 7;
 }
 return audio_status(s,p);
}
#endif
