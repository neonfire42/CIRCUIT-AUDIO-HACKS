#include <stdint.h>
#ifndef CAP
#define CAP 2
#endif
_Static_assert(CAP==2 || CAP==8,"select stereo or eight stems");
enum {N=256, OUT=2, SCALE=16384};
typedef struct {
    int16_t in[N][CAP];
    unsigned ir,ic;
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
    unsigned n=48+(a->ic>176)-(a->ic<96);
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
