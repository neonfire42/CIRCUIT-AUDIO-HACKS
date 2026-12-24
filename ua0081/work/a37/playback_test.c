#include "playback.c"
#include <assert.h>
#include <stdio.h>
static Playback p;
static uint8_t tx[64][3],buf[196],fb[3];
static void packet(unsigned e,unsigned frame,unsigned n){
    for(unsigned i=0;i<n;i++){
        uint16_t l=(frame+i)*173u,r=~l;
        buf[4*i]=l;buf[4*i+1]=l>>8;buf[4*i+2]=r;buf[4*i+3]=r>>8;
    }
    assert(playback_packet(&p,e,2,buf,4*n));
}
static void mute(void){
    assert(playback_pull(&p,tx)==PB_MUTE);
    for(unsigned i=0;i<64;i++)assert(tx[i][0]==64&&!tx[i][1]&&!tx[i][2]);
}
int main(int argc,char **argv){
    (void)argv;
    int emit=argc>1;
    unsigned e=playback_alt(&p,1);
    assert(!playback_packet(&p,e-1,2,buf,192));
    assert(!playback_packet(&p,e,1,buf,192));
    mute();
    for(unsigned i=0;i<10;i++)packet(e,48*i,48);
    assert(!playback_packet(&p,e,2,buf,192));mute();
    packet(e,0,48);assert(!playback_packet(&p,e,2,buf,191));mute();
    playback_alt(&p,0);assert(playback_pull(&p,tx)==PB_ANALOG);
    assert(!playback_feedback(&p,e,131,fb));
    for(int drift=-100;drift<=100;drift+=100){
        unsigned epoch=playback_alt(&p,1);
        assert(!playback_packet(&p,e,2,buf,192));
        p.head=p.tail=UINT32_MAX-88;
        unsigned sent=0,got=0,frac=0,rate=48*16384,lo=512,hi=0;
        int phase=0;
        for(unsigned ms=0;ms<(emit?1000u:60000u);ms++){
            frac+=rate;unsigned frames=frac>>14;frac&=16383;
            assert(frames>=47&&frames<=49);
            packet(epoch,sent,frames);sent+=frames;
            assert(playback_feedback(&p,epoch,131,fb));
            rate=fb[0]+256u*fb[1]+65536u*fb[2];
            phase+=48*(1000000+drift);
            while(phase>=32000000){
                phase-=32000000;
                if(!got&&sent<256){mute();continue;}
                assert(playback_pull(&p,tx)==PB_DATA);
                for(unsigned j=0;j<64;j++){
                    unsigned v=((got+j/2)*173u)&65535;
                    if(j&1)v^=65535;
                    assert(tx[j][0]==64&&tx[j][1]==v/256&&tx[j][2]==v%256);
                    if(emit){putchar(tx[j][1]);putchar(tx[j][2]);putchar(0);}
                }
                got+=32;
            }
            assert(p.head-p.tail==sent-got);
            if(got&&sent-got<lo)lo=sent-got;
            if(sent-got>hi)hi=sent-got;
        }
        if(emit)return 0;
        while(p.head-p.tail>=32)assert(playback_pull(&p,tx)==PB_DATA);
        mute();assert(!p.primed&&p.tail==p.head);
        fprintf(stderr,"%+d ppm %u frames, fill %u..%u, RAM %zu bytes\n",drift,got,lo,hi,sizeof p);
    }
}
