/* 48 kHz stereo PCM16 LE. One USB IRQ producer and one DSP task consumer.
   Change stream only after draining USB endpoints and quiescing the task.
   Each submitted endpoint buffer must retain its original generation. */
#include <stdint.h>
enum {PB_CAP=512, PB_PRIME=256, PB_BLOCK=32, PB_OUT=2, PB_FB=131};
typedef struct {
    uint32_t sample[PB_CAP];
    uint32_t head,tail,generation,gap,observed;
    unsigned active,primed,quiet_frames,silent_packets;
} Playback;
#define PB_LOAD(v) __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define PB_STORE(v,x) __atomic_store_n(&(v),(x),__ATOMIC_RELEASE)
_Static_assert(__atomic_always_lock_free(4,0),"word atomics required");
uint32_t playback_alt(Playback *p,unsigned on){
    p->quiet_frames=PB_CAP;p->active=!!on;p->primed=p->gap=p->observed=p->head=p->tail=0;
    if(!++p->generation)++p->generation;
    return p->generation;
}
int playback_packet(Playback *p,uint32_t epoch,unsigned ep,const uint8_t *data,unsigned n){
    if(!p->active||epoch!=p->generation||ep!=PB_OUT)return 0;
    uint32_t h=p->head;
    if(!data||n<188||n>196||(n&3)){
        PB_STORE(p->gap,p->gap+1u);return 0;
    }
    /* Suppress exact digital silence only. Keep one full ring of trailing
       zeros so queued musical tails play out before the worker goes idle. */
    unsigned any=0;
    for(unsigned i=0;i<n;i++)any|=data[i];
    if(any)p->quiet_frames=0;
    else if(p->quiet_frames>=PB_CAP){p->silent_packets++;return 1;}
    else p->quiet_frames+=n/4;
    if(h-PB_LOAD(p->tail)>PB_CAP-n/4){
        PB_STORE(p->gap,p->gap+1u);
        return 0;
    }
    for(unsigned i=0;i<n;i+=4){
        uint32_t a=data[i]|(uint32_t)data[i+1]<<8;
        uint32_t b=data[i+2]|(uint32_t)data[i+3]<<8;
        p->sample[h++&(PB_CAP-1)]=a|(b<<16);
    }
    PB_STORE(p->head,h);
    return 1;
}
/* Called in the USB IRQ, after reception. Full-speed 10.14 feedback. */
int playback_feedback(Playback *p,uint32_t epoch,unsigned ep,uint8_t out[3]){
    if(!p->active||epoch!=p->generation||ep!=PB_FB||!out)return 0;
    unsigned fill=p->head-PB_LOAD(p->tail);
    if(fill>PB_CAP)return 0;
    int rate=48*16384+(PB_LOAD(p->primed)?(PB_PRIME+16-(int)fill)*16:0);
    out[0]=rate;out[1]=rate>>8;out[2]=rate>>16;
    return 1;
}
enum PlaybackState {PB_ANALOG, PB_MUTE, PB_DATA};
/* Each proposed exchange is command, MSB, LSB. No peripheral writes.
   Requires a duplex DSP handler before this can be connected to SPI. */
enum PlaybackState playback_pull(Playback *p,uint8_t tx[64][3]){
    if(!p->active)return PB_ANALOG;
    uint32_t t=p->tail,g=PB_LOAD(p->gap),h=PB_LOAD(p->head);
    if(g==p->observed && h-t<=(uint32_t)PB_CAP && h-t>=(p->primed?PB_BLOCK:PB_PRIME)){
        for(unsigned i=0;i<PB_BLOCK;i++){
            uint32_t v=p->sample[(t+i)&(PB_CAP-1)];
            tx[2*i][0]=tx[2*i+1][0]=0x40;
            tx[2*i][1]=v>>8;tx[2*i][2]=v;
            tx[2*i+1][1]=v>>24;tx[2*i+1][2]=v>>16;
        }
        if(PB_LOAD(p->gap)==g){
            PB_STORE(p->tail,t+PB_BLOCK);PB_STORE(p->primed,1);
            return PB_DATA;
        }
    }
    if(g!=p->observed||p->primed)PB_STORE(p->tail,h);
    p->observed=g;PB_STORE(p->primed,0);
    for(unsigned i=0;i<64;i++){tx[i][0]=0x40;tx[i][1]=tx[i][2]=0;}
    return PB_MUTE;
}
