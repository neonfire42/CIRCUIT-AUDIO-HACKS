/* READY is consumed by the DSP once per 32 frames. Retry a busy mailbox
   after a short delay and give a newly published block time to be read.
   The stock millisecond tick limits the delay across SysTick wraps. */
typedef struct {
 unsigned last_ms, last_tick, divisor, reads, deferred;
} TxPoll;

static int tx_poll_due(const TxPoll *poll,unsigned now,unsigned tick,unsigned period){
 if(!poll->divisor||now!=poll->last_ms||period<1000)return 1;
 return timer_forward(poll->last_tick,tick,period)>=period/poll->divisor;
}

static int tx_read_ready(State *s,unsigned *ready){
 TxPoll *poll=&s->tx_poll;
 if(!tx_poll_due(poll,service_time(),CAPTURE_SYSTICK_VALUE,CAPTURE_SYSTICK_RELOAD+1)){
    poll->deferred++;
    return 0;
 }
 poll->reads++;
 if(!spi_read4486(&s->w.timing,READY_ADDR,ready))return -1;
 if(*ready==1){
    poll->last_tick=CAPTURE_SYSTICK_VALUE;
    poll->last_ms=service_time();
    poll->divisor=12;
 }else poll->divisor=0;
 return 1;
}
