/* Only invoke from the serialized DSP service while its semaphore is held.
   No ARM hooks installed. No DSP routine may run inside a USB critical section. */
#include "feed.c"
enum { BOOT, WAIT_IDLE, PAUSED, STREAM, STOPPED };
enum { RUN_ADDR=0x3d89, IDLE_ADDR=0x3d8a, SR_ADDR=0x3d8b, SR_SA=1u<<17 };
typedef struct {
 Feed feed;
 unsigned epoch,late,last_service_ms,last_service_end_ms,max_service_gap_ms;
 unsigned gap_capture_ms,gap_stock_ms;
 uint8_t phase,waits,spi_mode,probe,timing_valid;
 int (*command)(void*,unsigned,unsigned);
} Worker;
/* Until streaming starts, epoch holds the last idle poll time.
   A fast main loop must not exhaust the retry count before one DSP block. */
static int poll_due(Worker *s,unsigned now){
 if(now==s->epoch)return 0;
 s->epoch=now;
 return 1;
}
#ifdef TARGET_4486
static unsigned service_time(void){return ((unsigned(*)(void))0x0801bd91u)();}
#else
static unsigned service_time(void){static unsigned simulated;return ++simulated;}
#endif
static int stop_producer(Worker *s){
 s->phase=WAIT_IDLE;s->waits=0;s->epoch=service_time();
 if(s->command(s->feed.ctx,RUN_ADDR,0))return 0;
 note_fault(&s->feed.engine->ep.g.a.board,DSP_COMMAND);
 s->phase=STOPPED;return -1;
}
int service(Worker *s){
 Feed *f=&s->feed;
 if(s->phase==STOPPED)return -1;
 if(s->phase==BOOT)return stop_producer(s);
 if(s->phase==WAIT_IDLE){
   if(!poll_due(s,service_time()))return 0;
   uint32_t value;
   int valid=f->read24(f->ctx,IDLE_ADDR,&value)&&value<=1;
   if(!valid||++s->waits>16){
      note_fault(&f->engine->ep.g.a.board,valid?DSP_IDLE_TIMEOUT:DSP_IDLE);
      s->phase=STOPPED;return -1;
   }
   if(!value)return 0;
   if(!f->read24(f->ctx,SR_ADDR,&value)||value>0xffffff||(value&SR_SA)){
      note_fault(&f->engine->ep.g.a.board,DSP_ARITHMETIC_MODE);
      s->phase=STOPPED;return -1;
   }
   s->phase=PAUSED;f->slot=f->halt=f->overrun_seen=0;
 }
 f->lock(f->ctx);
 unsigned epoch=f->engine->ep.g.a.board.ctl.epoch[0];
 int active=active_capture(f);
 f->unlock(f->ctx);
 if(s->phase==PAUSED){
   if(!active)return 0;
   s->epoch=epoch;
   if(!s->command(f->ctx,RUN_ADDR,1)){note_fault(&f->engine->ep.g.a.board,DSP_COMMAND);stop_producer(s);return -1;}
   s->phase=STREAM;return 0;
 }
 if(!active||s->epoch!=epoch)return stop_producer(s);
 int done=0;
 while(done<2){
   int result=feed_bound(f,s->epoch,1);
   if(result<0){s->late++;stop_producer(s);return -1;}
   if(!result)break;
   done++;
 }
 return done;
}
/* The stock writer compares the requested word address with its cached
   auto-increment address. A stock read sends a new address command while
   leaving that cache untouched. Mark it invalid before a subsequent write. */
static inline void forget_dsp_write_address(volatile uint16_t *address_cache){
 *address_cache=UINT16_MAX;
}
#ifdef TARGET_4486
#define DSP_WRITE_ADDRESS_4486 ((volatile uint16_t*)0x20003d00u)
/* The stock transfer functions have no reliable error status. These wrappers
   check address and alignment, not physical delivery. */
static int stock_read(void *ctx,unsigned address,uint32_t *v){
 (void)ctx;
 if(address<0x3d80||address>0x3e8f)return 0;
 typedef uint32_t (*Read)(unsigned,unsigned);
 *v=((Read)0x08029345u)(0,address)>>8;
 forget_dsp_write_address(DSP_WRITE_ADDRESS_4486);
 return 1;
}
static int stock_command(void *ctx,unsigned address,unsigned value){
 (void)ctx;
 if(!(address==RUN_ADDR&&value<=1)&&!(address>=0x3d83&&address<=0x3d86&&value==0))return 0;
 typedef void (*Write)(unsigned,unsigned,unsigned);
 if(address==RUN_ADDR)value|=0x5a6cu;
 ((Write)0x080292f9u)(0,value<<8,address);
 return 1;
}
static int stock_ack(void *ctx,unsigned address){return stock_command(ctx,address,0);}
void attach_worker(Worker *s,Engine *e,void *context,void (*enter)(void*),void (*leave)(void*)){
 s->feed.engine=e;s->feed.ctx=context;s->feed.lock=enter;s->feed.unlock=leave;
 s->feed.read24=stock_read;s->feed.ack=stock_ack;s->command=stock_command;
}
#endif
