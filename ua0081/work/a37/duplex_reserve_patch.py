from probe import change

def apply(work):
    target=work/'a17/target.c'
    change(target,' if(s->workload==2)return;\n#ifdef AUDIO_PRIORITY33',
           ''' if(s->workload==2)return;
 /* The regular stock worker can still capture. Only yield the optional
    read to stock tasks while duplex has at least 22 ms of queued audio.
    Snapshot the IRQ-owned queue count once. */
 if(s->workload==0&&s->pump.stream.running){
    Audio *queue=&s->e.ep.g.a.board.ctl.dev.q;
    unsigned frames=*(volatile unsigned *)&queue->ic;
    if(frames>=AUDIO_LOW_WATERMARK&&frames<=N){
       queue->deferred++;
       return;
    }
 }
#ifdef AUDIO_PRIORITY33''')
