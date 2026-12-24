/* Circuit Tracks duplex transport model v0.2. No device I/O.
   cc -O2 -DTEST -DCAP=8 tracks_duplex.c -o duplex && ./duplex
   Repeat with CAP=2. Serialize calls, zero initialize, prime both queues
   with 192 frames. On error mute, clear and re-prime. One USB tick/ms.
   Feedback is a proposed full-speed 10.14 value, not a USB driver.
   CAP=8 expects pre-routed mono stems. DSP routing is not implemented. */
#include <stdint.h>
#ifndef CAP
#define CAP 2
#endif
_Static_assert(CAP==2 || CAP==8,"select stereo or eight stems");
enum {N=384, OUT=2, SCALE=16384};
typedef struct {
    int16_t in[N][CAP],out[N][OUT];
    unsigned ir,ic,orr,oc;
} Audio;
int capture(Audio *a,const int16_t *src){
    if(a->ic>N-32)return 0;
    for(unsigned i=0;i<32;i++){
        unsigned k=(a->ir+a->ic++)%N;
        for(int c=0;c<CAP;c++)a->in[k][c]=*src++;
    }
    return 1;
}
unsigned transmit(Audio *a,uint8_t *p,unsigned space){
    unsigned n=48+(a->ic>272)-(a->ic<176);
    if(a->ic<n||space<n*2*CAP)return 0;
    for(unsigned i=0;i<n;i++){
        for(int c=0;c<CAP;c++){
            uint16_t v=a->in[a->ir][c]; *p++=v; *p++=v>>8;
        }
        a->ir=(a->ir+1)%N;
    }
    a->ic-=n;
    return n*2*CAP;
}
int receive(Audio *a,const uint8_t *p,unsigned bytes){
    if(bytes%4||bytes<188||bytes>196||a->oc+bytes/4>N)return 0;
    for(unsigned i=0;i<bytes/4;i++){
        unsigned k=(a->orr+a->oc++)%N;
        for(int c=0;c<OUT;c++,p+=2)a->out[k][c]=(int16_t)(p[0]+256*p[1]);
    }
    return 1;
}
int playback(Audio *a,int16_t *dst){
    if(a->oc<32){
        for(int i=0;i<64;i++)dst[i]=0;
        return 0;
    }
    for(int i=0;i<32;i++){
        for(int c=0;c<OUT;c++)*dst++=a->out[a->orr][c];
        a->orr=(a->orr+1)%N;
    }
    a->oc-=32;
    return 1;
}
/* After reception, aim for 192 queued frames plus average block phase. */
unsigned feedback(const Audio *a){
    return 48*SCALE+(208-(int)a->oc)*16;
}
#ifdef TEST
#include <assert.h>
#include <stdio.h>
static int16_t sample(unsigned i,int c){return (int16_t)(i*13u+c*7919u);}
static void send_frames(Audio *a,unsigned start,unsigned count){
    uint8_t b[196];
    assert(count>=47&&count<=49);
    for(unsigned i=0;i<count*2;i++){
        uint16_t v=sample(start+i/2,i%2+10);
        b[2*i]=v;b[2*i+1]=v>>8;
    }
    assert(receive(a,b,count*4));
}
static void produce(Audio *a,unsigned start){
    int16_t b[32*CAP];
    for(unsigned i=0;i<32*CAP;i++)b[i]=sample(start+i/CAP,i%CAP);
    assert(capture(a,b));
}
static void run(int ppm,int jitter){
    Audio a={0};
    unsigned sent=0,host=192,played=0,phase=0,rate=48*SCALE;
    unsigned lo=N,hi=0;
    for(int i=0;i<192;i+=32)produce(&a,i);
    for(int i=0;i<192;i+=48)send_frames(&a,i,48);
    for(int ms=1;ms<=600000;ms++){
        unsigned target=48LL*ms*(1000000+ppm)/32000000*32;
        if(jitter&&ms%17==0)target-=32;
        while(played<target){
            int16_t out[64];
            produce(&a,192+played);
            assert(playback(&a,out));
            for(int i=0;i<64;i++)assert(out[i]==sample(played+i/2,10+i%2));
            played+=32;
        }
        if(a.oc<lo)lo=a.oc;
        if(a.ic>hi)hi=a.ic;
        phase+=rate;
        send_frames(&a,host,phase/SCALE);
        host+=phase/SCALE;phase%=SCALE;
        if(ms%8==0)rate=feedback(&a);
        uint8_t b[98*CAP];
        unsigned bytes=transmit(&a,b,sizeof b);
        assert(bytes>=94*CAP&&bytes<=98*CAP);
        for(unsigned i=0;i<bytes/2;i++)
            assert(b[2*i]+256*b[2*i+1]==(uint16_t)sample(sent+i/CAP,i%CAP));
        sent+=bytes/(2*CAP);
        assert(a.ic==192+played-sent&&a.oc==host-played);
        if(a.ic<lo)lo=a.ic;
        if(a.oc>hi)hi=a.oc;
    }
    printf("%d+2 %+d ppm jitter=%d queues=%u..%u OK\n",CAP,ppm,jitter,lo,hi);
}
int main(void){
    Audio a={0};int16_t dst[64]={1};uint8_t b[200]={0};
    assert(!playback(&a,dst)&&!dst[0]);
    assert(!receive(&a,b,193)&&!receive(&a,b,200)&&!receive(&a,b,0));
    assert(!transmit(&a,b,sizeof b));
    a.ic=a.oc=N;
    assert(!capture(&a,0)&&!receive(&a,b,192)&&!transmit(&a,b,1));
    for(int p=-100;p<=100;p+=100)for(int j=0;j<2;j++)run(p,j);
}
#endif
