/* Compile-only duplex adapter. Setup runs serialized with the worker.
   Completion tags must be retained by the controller at submission.
   The live callback dispatcher and endpoint retirement are not linked. */
#include "../a16/board.c"
#include "stock_stream.c"
static const uint8_t duplex_descriptor[]={
 8,11,2,3,1,0,0,0, IFACE(2,0,0,1),10,36,1,0,1,52,0,2,3,4,
 12,36,2,1,LE(0x603),0,2,3,0,0,0,
 9,36,3,2,LE(0x101),0,1,0,
 12,36,2,3,LE(0x101),0,2,3,0,0,0,
 9,36,3,4,LE(0x603),0,3,0,
 AS(3,1,2,2),9,5,130,5,196,0,1,0,0,CS_EP,
 AS(4,2,3,2),9,5,PB_OUT,5,196,0,1,0,PB_FB,CS_EP,
 9,5,PB_FB,0x11,3,0,1,3,0
};
_Static_assert(sizeof duplex_descriptor==182 && CAP==2,"duplex descriptor");
unsigned duplex_config(uint8_t *out,unsigned capacity,const uint8_t *stock){
 if(!out||!stock||capacity<276)return 0;
 for(unsigned i=0;i<94;i++)out[i]=stock[i];
 Ports ports;
 if(extend_config(out,94,capacity,&ports)!=193||ports.in!=130||
    stock[68]!=1||stock[82]!=129)return 0;
 for(unsigned i=0;i<182;i++)out[94+i]=duplex_descriptor[i];
 out[2]=20;out[3]=1;out[4]=5;
 return 276;
}
typedef struct {
 Playback queue;
 _Alignas(4) uint8_t packet[196],feedback[4];
 unsigned opened,pending,serial,tag[2],failed;
} PlaybackUSB;
int setup_fifos(Board *b){
 return allocate_audio(b)&&!b->tx(b->pcd,3,FEEDBACK_WORDS);
}
static int arm_play(Board *b,PlaybackUSB *u,unsigned i){
 unsigned bit=1u<<i;
 if(u->failed||u->opened!=3||!u->queue.active||(u->pending&bit))return 0;
 if(i&&!playback_feedback(&u->queue,u->queue.generation,PB_FB,u->feedback))return 0;
 if(!++u->serial)++u->serial;
 u->tag[i]=u->serial;u->pending|=bit;
 if(i?b->send(b->usb,PB_FB,u->feedback,3):b->recv(b->usb,PB_OUT,u->packet,196)){
    u->pending&=~bit;u->failed=1;return 0;
 }
 return 1;
}
/* Call after controller confirms no DMA ownership. OUT shares the MIDI
   receive FIFO, so only the dedicated feedback IN FIFO may be flushed. */
int retire_play(Board *b,PlaybackUSB *u){
 playback_alt(&u->queue,0);
 if((u->opened&1)&&b->close(b->usb,PB_OUT))u->failed=1;
 if((u->opened&2)&&(b->close(b->usb,PB_FB)||b->flush(b->usb,PB_FB)))u->failed=1;
 u->opened=u->pending=0;
 return !u->failed;
}
int play_setup(Board *b,PlaybackUSB *u,const uint8_t q[8],uint8_t *reply){
 if((q[0]&31)!=1||q[4]!=4)return FORWARD;
 if(!b->ctl.configured||b->failed||u->failed||q[3]||q[5]||q[7])return STALL;
 if(q[0]==129&&q[1]==10&&!q[2]&&q[6]==1){*reply=u->queue.active;return SEND;}
 if(q[0]==129&&!q[1])return FORWARD;
 if(q[0]!=1||q[1]!=11||q[6]||q[2]>1)return STALL;
 if(q[2]==u->queue.active)return ACK;
 if(!q[2])return retire_play(b,u)?ACK:STALL;
 if(b->open(b->usb,PB_OUT,1,196))return STALL;
 u->opened=1;
 if(!b->open(b->usb,PB_FB,1,3)){
    u->opened=3;playback_alt(&u->queue,1);
    if(arm_play(b,u,0)&&arm_play(b,u,1))return ACK;
 }
 /* If the first transfer started, defer close until the driver drains. */
 if(!u->pending)retire_play(b,u);
 else u->failed=1;
 return STALL;
}
int play_complete(Board *b,PlaybackUSB *u,unsigned ep,unsigned tag,unsigned bytes){
 if(ep!=PB_OUT&&ep!=PB_FB)return FORWARD;
 unsigned i=ep==PB_FB,bit=1u<<i;
 if(!u->queue.active||u->failed||!b->ctl.configured||b->failed||
    !(u->pending&bit)||u->tag[i]!=tag)return STALL;
 u->pending&=~bit;
 if(!i)playback_packet(&u->queue,u->queue.generation,ep,u->packet,bytes);
 return arm_play(b,u,i)?ACK:STALL;
}
/* Task context only, under the DSP lock. Transition before consuming
   samples, including a close/reopen between two worker checkpoints. */
typedef struct { StockStream stream; uint32_t applied; } PlaybackWorker;
int play_service(PlaybackWorker *w,PlaybackUSB *u){
 Playback *p=&u->queue;
 unsigned want=p->active&&!u->failed;
 if(w->stream.failed)return PB_ERROR;
 if(w->applied!=p->generation||w->stream.running!=want){
    if(switch_mailbox(&w->stream,want)==PB_ERROR)return PB_ERROR;
    w->applied=p->generation;
 }
 return want?pump_pb(&w->stream,p):PB_WAIT;
}
