/* Host-only replay. DSP data is emitted by the instruction model. Timing
   input is supplied by the Python runner in units of one third microsecond. */
#ifdef A17_DSP_CAPTURE_REPLAY
#define AUDIO_QUEUE_FRAMES 1152
#define AUDIO_PRIME_FRAMES 1088
#define AUDIO_LOW_WATERMARK 1056
#define AUDIO_HIGH_WATERMARK 1120
#else
#define WIDE_DSP_CAPTURE_REPLAY
#define AUDIO_QUEUE_FRAMES 768
#define AUDIO_PRIME_FRAMES 640
#define AUDIO_LOW_WATERMARK 608
#define AUDIO_HIGH_WATERMARK 736
#endif
#include "service.c"
#ifdef A17_DSP_CAPTURE_REPLAY
#include "../a17/checkpoint_route.h"
static int replay_checkpoint(Worker *worker,volatile uint8_t *semaphore){
 int result=capture_at_task_boundary(worker,semaphore,1);
 return result<=CAPTURE_CHECKPOINT_SKIPPED?0:result;
}
#else
#include "gap_checkpoint.h"
static int replay_checkpoint(Worker *worker,volatile uint8_t *semaphore){
 return capture_checkpoint(worker,semaphore,NULL,NULL);
}
#endif
#include "dsp_wire_read.h"
#include "dsp_spi_poll.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { VECTOR_COUNT=1024, BLOCK_TICKS=2000, USB_TICKS=3000, END_TICKS=180000000,
       MAX_TURNS=1024 };

typedef struct {uint32_t delay,limit,busy;} Turn;
static uint8_t vectors[VECTOR_COUNT][DSP_PACKED_WORDS*3];
static Turn turns[MAX_TURNS];

typedef struct {
 uint8_t ready[DSP_CAPTURE_SLOTS];
 uint8_t pcm[DSP_CAPTURE_SLOTS][DSP_PACKED_WORDS*3];
 uint8_t semaphore[2];
 unsigned tail,source_blocks,drops,queued,peak,locked;
 DspWire wire;
 DspSpiPoll spi;
 unsigned wire_phase,wire_address;
 unsigned spi_sent,spi_received;
 uint32_t spi_cycles;
 uint8_t spi_request[3],spi_reply[3];
 uint16_t write_cache;
} Bus;

static void enter(void *ctx){Bus *b=ctx;assert(!b->locked);b->locked=1;}
static void leave(void *ctx){Bus *b=ctx;assert(b->locked);b->locked=0;}
static int read_slot_word(Bus *b,unsigned addr,uint32_t *value){
 if(addr==0x3d82){*value=b->drops!=0;return 1;}
 for(unsigned slot=0;slot<DSP_CAPTURE_SLOTS;slot++){
   if(addr==slot_ready(slot)){*value=b->ready[slot];return 1;}
   unsigned index=addr-slot_payload(slot);
   if(index<DSP_PACKED_WORDS){
     assert(b->ready[slot]);
     const uint8_t *word=b->pcm[slot]+3*index;
     *value=((uint32_t)word[0]<<16)|((uint32_t)word[1]<<8)|word[2];return 1;
   }
 }
 return 0;
}
static int wire_begin(void *ctx){
 Bus *b=ctx;
 assert(!b->locked&&!b->semaphore[0]&&!b->wire_phase);
 b->wire_phase=1;
 return 1;
}
static uint32_t spi_status(void *ctx){
 Bus *b=ctx;
 uint32_t status=b->spi_sent<3?DSP_SPI_TXE:0;
 if(b->spi_received<b->spi_sent)status|=DSP_SPI_RXNE|DSP_SPI_BSY;
 return status;
}
static uint8_t spi_receive(void *ctx){
 Bus *b=ctx;
 assert(b->spi_received<b->spi_sent);
 return b->spi_reply[b->spi_received++];
}
static void spi_transmit(void *ctx,uint8_t byte){
 Bus *b=ctx;
 assert(b->spi_sent<3);
 b->spi_request[b->spi_sent++]=byte;
}
static uint32_t spi_cycles(void *ctx){
 Bus *b=ctx;
 return b->spi_cycles++;
}
static int wire_exchange(void *ctx,const uint8_t tx[3],uint8_t rx[3]){
 Bus *b=ctx;
 unsigned phase=b->wire_phase;
 b->spi_sent=0;
 b->spi_received=0;
 uint32_t value=0;
 if(phase==2&&!read_slot_word(b,b->wire_address,&value))return 0;
 b->spi_reply[0]=(uint8_t)(value>>16);
 b->spi_reply[1]=(uint8_t)(value>>8);
 b->spi_reply[2]=(uint8_t)value;
 if(dsp_spi_exchange3(&b->spi,tx,rx)!=DSP_SPI_OK)return 0;
 const uint8_t *request=b->spi_request;
 if(phase==1){
   assert(request[0]==0x80);
   b->wire_address=(unsigned)request[1]<<8|request[2];
 }else{
   assert(phase==2&&request[0]==0x40&&!request[1]&&!request[2]);
 }
 b->wire_phase++;
 return 1;
}
static int wire_end(void *ctx){
 Bus *b=ctx;
 assert(b->wire_phase==3&&b->write_cache==UINT16_MAX);
 b->wire_phase=0;
 return dsp_spi_fence(&b->spi)==DSP_SPI_OK;
}
static int read_word(void *ctx,unsigned addr,uint32_t *value){
 Bus *b=ctx;
 return dsp_read_packed_word(&b->wire,addr,value);
}
static int ack(void *ctx,unsigned addr){
 Bus *b=ctx;
 assert(!b->locked&&!b->semaphore[0]&&b->write_cache==UINT16_MAX);
 for(unsigned slot=0;slot<DSP_CAPTURE_SLOTS;slot++){
   if(addr==slot_ready(slot)){
     assert(b->ready[slot]&&b->queued);
     b->ready[slot]=0;b->queued--;b->write_cache=(uint16_t)(addr+1);return 1;
   }
 }
 return 0;
}
static int unexpected_command(void *ctx,unsigned addr,unsigned value){
 (void)ctx;(void)addr;(void)value;
 assert(!"the replay should not enter DSP stop/restart");return 0;
}

static void produce(Bus *b){
 unsigned vector=b->source_blocks++%VECTOR_COUNT;
 if(b->ready[b->tail]){b->drops++;return;}
 memcpy(b->pcm[b->tail],vectors[vector],sizeof b->pcm[0]);
 b->ready[b->tail]=1;
 b->tail=(b->tail+1)%DSP_CAPTURE_SLOTS;
 if(++b->queued>b->peak)b->peak=b->queued;
}

static void replay(unsigned turn_count,unsigned block_ticks,unsigned phase,int clean){
 Bus bus={.semaphore={1,1}};
 bus.spi=(DspSpiPoll){.context=&bus,.status=spi_status,.receive=spi_receive,
                     .transmit=spi_transmit,.cycles=spi_cycles,.cycle_limit=16,.poll_limit=16};
 bus.wire=(DspWire){.context=&bus,.begin=wire_begin,.exchange3=wire_exchange,
                   .end=wire_end,.write_cache=&bus.write_cache};
 Engine e={.ep={.owned=1}};
 Board *b=&e.ep.g.a.board;
 Control *ctl=&b->ctl;
 ctl->configured=1;
 ctl->dev.ports.in=130;
 assert(set_alt(&ctl->dev,3,1));
 Worker worker={.phase=STREAM,.probe=68,.command=unexpected_command,
   .feed={.engine=&e,.ctx=&bus,.read24=read_word,.ack=ack,.lock=enter,.unlock=leave}};
 unsigned turn_index=0,pass_blocks=0,source=0,usb=phase;
 unsigned checkpoint=turns[0].delay,finish=END_TICKS;
 unsigned heard_samples=0,bad_samples=0,busy=0;
 for(;;){
   unsigned now=source;
   if(usb<now)now=usb;
   if(checkpoint<now)now=checkpoint;
   if(finish<now)now=finish;
   if(now>=END_TICKS)break;
   if(now==source){produce(&bus);source+=BLOCK_TICKS;}
   if(now==finish){
     int result;
     if(turns[turn_index].limit==1){
       result=replay_checkpoint(&worker,bus.semaphore);
     }else{
       bus.semaphore[0]=0;
       result=feed_bound(&worker.feed,worker.epoch,1);
       bus.semaphore[0]=1;
     }
     assert(result==1&&!bus.locked&&bus.semaphore[0]==1);
     finish=END_TICKS;checkpoint=now;pass_blocks++;
   }
   if(now==usb){
     uint8_t packet[196];
     unsigned before=ctl->dev.q.missing_frames;
     unsigned length=next_in(ctl,130,ctl->epoch[0],packet,sizeof packet);
     assert(length>=188&&length<=196&&length%4==0);
     if(ctl->dev.rec==2){
       unsigned padding=ctl->dev.q.missing_frames-before;
       assert(padding<=length/4);
       unsigned audio_bytes=length-padding*4;
       for(unsigned i=0;i<audio_bytes;i+=2){
         uint16_t got=(uint16_t)(packet[i]|(uint16_t)packet[i+1]<<8);
         uint16_t expected=(uint16_t)(heard_samples++*31337u);
         bad_samples+=got!=expected;
       }
       for(unsigned i=audio_bytes;i<length;i++)assert(!packet[i]);
     }else{
       for(unsigned i=0;i<length;i++)assert(!packet[i]);
     }
     usb+=USB_TICKS;
   }
   if(now==checkpoint){
     const Turn *turn=&turns[turn_index];
     if(!turn->busy&&bus.ready[worker.feed.slot]&&pass_blocks<turn->limit&&ctl->dev.q.ic<=N-32){
       finish=now+block_ticks;checkpoint=END_TICKS;
     }else{
       if(turn->busy){
         bus.semaphore[0]=0;
         assert(!replay_checkpoint(&worker,bus.semaphore)&&bus.semaphore[0]==0);
         bus.semaphore[0]=1;busy++;
       }
       pass_blocks=0;
       turn_index=(turn_index+1)%turn_count;
       checkpoint=now+turns[turn_index].delay;
     }
   }
 }
 assert(heard_samples&&heard_samples+2*ctl->dev.q.ic==worker.feed.blocks*64);
 if(clean)assert(!bus.drops&&!ctl->dev.q.missing_frames&&!bad_samples);
 else assert(bus.drops||ctl->dev.q.missing_frames);
 printf("%u %u %u %u %u %u\n",bus.drops,ctl->dev.q.missing_frames,bad_samples,
        heard_samples,bus.peak,busy);
}

int main(void){
 uint32_t params[4];
 assert(fread(vectors,sizeof vectors,1,stdin)==1);
 assert(fread(params,sizeof params,1,stdin)==1);
 assert(params[0]>0&&params[0]<=MAX_TURNS&&params[1]>0&&params[2]<USB_TICKS&&params[3]<=1);
 for(unsigned i=0;i<params[0];i++){
   uint32_t row[3];assert(fread(row,sizeof row,1,stdin)==1);
   assert(row[0]>0&&(row[1]==1||row[1]==2)&&row[2]<=1);
   turns[i]=(Turn){row[0],row[1],row[2]};
 }
 replay(params[0],params[1],params[2],params[3]);
}
