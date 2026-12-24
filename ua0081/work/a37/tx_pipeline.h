/* Persistent buffers: never point DMA at a worker stack. One producer
   (USB), one serialized DSP consumer. Preview never advances the ring. */
typedef struct {
 uint8_t data[2][132];
 unsigned index,valid,gen,tail,gap,mode,writes,hits;
} TxPipeline;
_Static_assert(sizeof(TxPipeline)==296,"tx layout");
static void tx_preview(TxPipeline *t,Playback *q){
 t->valid=0;
 unsigned gen=PB_LOAD(q->generation),tail=q->tail,gap=PB_LOAD(q->gap);
 unsigned n=PB_LOAD(q->head)-tail;
 if(!q->active||!q->primed||gap!=q->observed||n<32||n>PB_CAP)return;
 uint8_t *out=t->data[t->index^1];
 for(unsigned i=0;i<32;i++){
   unsigned v=q->sample[(tail+i)&(PB_CAP-1)];
   out[i*4]=v>>8;out[i*4+1]=v;out[i*4+2]=v>>24;out[i*4+3]=v>>16;
 }
 out[128]=0;
 t->gen=gen;t->tail=tail;t->gap=gap;t->valid=1;
}
/* Called with the same IRQ exclusion as playback_pull. */
static int tx_take(TxPipeline *t,Playback *q,uint8_t block[64][3]){
 if(t->valid&&q->active&&q->primed&&q->generation==t->gen&&
    q->tail==t->tail&&q->gap==t->gap&&q->observed==t->gap&&
    q->head-q->tail>=32&&q->head-q->tail<=PB_CAP){
    t->index^=1;t->valid=0;t->hits++;
    PB_STORE(q->tail,q->tail+32);return PB_DATA;
 }
 t->valid=0;
 int rc=playback_pull(q,block);
 if(rc==PB_DATA){
   uint8_t *out=t->data[t->index];
   for(unsigned i=0;i<64;i++){out[2*i]=block[i][1];out[2*i+1]=block[i][2];}
   out[128]=0;
 }
 return rc;
}
