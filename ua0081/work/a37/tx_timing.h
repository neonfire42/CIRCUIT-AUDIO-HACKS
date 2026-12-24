/* One in 64 accepted launches. Keep raw peaks and scale sums to fit
   32-bit accumulators for 100,000 samples at up to 400 MHz. */
typedef struct {
 unsigned samples, skipped;
 unsigned sum[3], peak[3];
} TxTiming;

static void tx_record_timing(TxTiming *timing, unsigned period,
                             unsigned start, unsigned launched,
                             unsigned prepared, unsigned retired,
                             unsigned milliseconds){
 if(!period || timing->samples>=100000)return;
 unsigned elapsed[3]={
    timer_forward(start,launched,period),
    timer_forward(launched,prepared,period),
    timer_forward(prepared,retired,period)
 };
 if(milliseconds>1 || (milliseconds==1 && retired<=start) ||
    elapsed[0]+elapsed[1]+elapsed[2]>=period){
    timing->skipped++;
    return;
 }
 for(unsigned i=0;i<3;i++){
    timing->sum[i]+=(elapsed[i]+8u)>>4;
    if(elapsed[i]>timing->peak[i])timing->peak[i]=elapsed[i];
 }
 timing->samples++;
}

static unsigned tx_timing_status(uint8_t *reply){
 State *s=bound_state();
 if(!s)return 0;
 const TxTiming *t=&s->tx_timing;
 unsigned values[]={t->samples,t->skipped,CAPTURE_SYSTICK_RELOAD+1,
                    t->sum[0],t->peak[0],t->sum[1],t->peak[1],
                    t->sum[2],t->peak[2]};
 const uint8_t header[]={240,125,67,66,88,1};
 unsigned n=0;
 for(unsigned i=0;i<sizeof(header);i++)reply[n++]=header[i];
 for(unsigned i=0;i<sizeof(values)/sizeof(values[0]);i++){
    for(unsigned j=0;j<5;j++){
       reply[n++]=values[i]&127;
       values[i]>>=7;
    }
 }
 reply[n++]=247;
 return n;
}
