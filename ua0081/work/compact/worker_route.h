/* The stock main loop owns the DSP semaphore across this call. Do not
   acquire it recursively. Caller overwrites r0 immediately after return. */
typedef void (*DspLoad)(unsigned);
typedef void (*DspPass)(void);
/* Only replace the primary program transfer. Keep the original table
   intact for unbound starts, alternate loads and recovery. */
uintptr_t select_program(State *s,uintptr_t original,unsigned channel,uintptr_t staged){
 if(!s||channel!=0||original!=0x080101f0u||s->e.ep.g.a.board.failed||
    !staged||(staged&3))return original;
 return staged;
}
void route_load(State *s,unsigned selector,DspLoad stock){
 if(s){
   s->main_loaded=0;s->w.spi_mode=0;
   Feed *f=&s->w.feed;
   if(f->engine==&s->e&&f->lock&&f->unlock){
     f->lock(f->ctx);
     Control *ctl=&s->e.ep.g.a.board.ctl;
     if(ctl->dev.rec){
       ctl->epoch[0]++;
       set_alt(&ctl->dev,3,1);
     }
     f->unlock(f->ctx);
   }
 }
 stock(selector);
 if(!s)return;
 s->w.phase=BOOT;
 s->w.feed.halt=0;
 s->w.feed.slot=0;
 s->w.waits=0;
 if(selector!=0)s->main_loaded=0;
}
/* Stock loader selects BR=0, CPOL=CPHA=1 and enables SPI after load.
   Never alter its clock or access the peripheral from a MIDI callback. */
int capture_bus_ready(State *s,uint32_t cr1){
 s->w.spi_mode=(uint8_t)(cr1&127u);
 return (cr1&127u)==0x47u;
}
int route_worker(State *s,DspPass stock){
 stock();
 if(!s||!s->main_loaded||s->w.feed.engine!=&s->e)return 0;
 Worker *w=&s->w;
 if(!w->feed.lock||!w->feed.unlock||!w->feed.read24||
    !w->command||!w->feed.ack)return 0;
#ifdef TARGET_4486
 if(!capture_bus_ready(s,*(volatile const uint32_t*)0x40003800u))return 0;
#endif
 return service(w);
}
#ifdef TARGET_4486
/* Non-nesting. Mask only queue and epoch accesses. Never mask SPI I/O. */
static void usb_enter4486(void *ctx){
 unsigned mask;
 __asm__ volatile("mrs %0, primask\n\tcpsid i":"=r"(mask)::"memory");
 ((State*)ctx)->saved_mask=(uint8_t)mask;
}
static void usb_leave4486(void *ctx){
 unsigned mask=((State*)ctx)->saved_mask;
 __asm__ volatile("msr primask, %0"::"r"(mask):"memory");
}
void transfer4486(uintptr_t original,unsigned channel){
 State *s=bound_state();
 uintptr_t chosen=select_program(s,original,channel,CAPTURE_SLOT);
 ((void(*)(uintptr_t,unsigned))0x08029201u)(chosen,channel);
 if(s&&s==bound_state())s->main_loaded=(chosen==CAPTURE_SLOT&&chosen!=original);
}
void loader4486(unsigned selector){
 route_load(bound_state(),selector,(DspLoad)0x08029261u);
}
void worker4486(void){
 (void)route_worker(bound_state(),(DspPass)0x08021393u);
}
#endif
