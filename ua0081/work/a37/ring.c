/* Offline candidate for the input side of a shared X/Y ring.
   The model represents Y only. No device addresses are dereferenced. */
#include "inputs.c"
enum { RING_WORDS=1024, BLOCK_WORDS=64 };
typedef struct { uint32_t y[RING_WORDS]; } CandidateRing;

/* Supply word offsets, not physical addresses. Caller owns one completed
   block and serializes USB callbacks. A stalled cursor cannot consume PCM. */
int route_completed_block(Device *d, CandidateRing *ring, unsigned read,
                          unsigned write) {
    if(read>=RING_WORDS || write>=RING_WORDS || (read|write)&1 ||
       ((write-read)&(RING_WORDS-1))<BLOCK_WORDS) return -1;
    if(!d->play) return ANALOG;
    InputBlock block;
    enum Source source=select_inputs(d,&block);
    for(unsigned i=0;i<32;i++){
        unsigned offset=(read+2*i)&(RING_WORDS-1);
        ring->y[offset]=block.mono[0][i];
        ring->y[offset+1]=block.mono[1][i];
    }
    return source;
}
