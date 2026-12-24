/* Host-only transport contract. Requires a new DSP command handler.
   Never send this to the stock ISR. The final 21 requests must not
   advance the recording cursor past the 43-word capture payload. */
#include "ring.c"
#include <string.h>
enum { CAPTURE_BYTES=129, EXCHANGES=64 };
typedef struct {
    uint8_t tx[EXCHANGES][3];
    uint8_t rx[CAPTURE_BYTES];
    InputBlock staged;
    unsigned count;
    enum Source source;
} Exchange;

static void start_block(Exchange *e,Device *d){
    *e=(Exchange){0};
    InputBlock pcm={0};
    e->source=select_inputs(d,&pcm);
    for(unsigned i=0;i<64;i++){
        uint32_t v=pcm.mono[i%2][i/2];
        e->tx[i][0]=0x40;
        e->tx[i][1]=v>>16;
        e->tx[i][2]=v>>8;
    }
}
/* Proposed DSP-side framing. Only a completed transaction publishes
   playback. Incomplete transactions discard both partial blocks. */
static int exchange_word(Exchange *e,unsigned index,const uint8_t capture[129]){
    if(index>=64||index!=e->count||e->tx[index][0]!=0x40){
        e->count=65;
        return 0;
    }
    uint8_t *p=e->tx[index];
    e->staged.mono[index%2][index/2]=((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8);
    if(index<43)memcpy(e->rx+3*index,capture+3*index,3);
    e->count++;
    return 1;
}
static int finish_block(Exchange *e,int fenced,InputBlock *dst,uint8_t *capture){
    int ok=e->count==64&&fenced&&!e->rx[128];
    e->count=65;
    if(e->source!=ANALOG)*dst=ok?e->staged:(InputBlock){0};
    if(ok)memcpy(capture,e->rx,128);
    return ok;
}
