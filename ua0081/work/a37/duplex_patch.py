from combined import build
from probe import change,here
def apply(w):
    build(w,prepare=True)
    a=w/'a16';b=w/'a17';c=w/'a37'
    change(a/'runtime.c','unsigned pad;','unsigned sent_blocks;')
    change(a/'worker_route.h','int route_worker(', '#include "../a37/playback_target.h"\nint route_worker(')
    change(a/'worker_route.h',' if(w->phase==STREAM&&active_capture', ' pb_worker(s);\n if(w->phase==STREAM&&active_capture')
    change(a/'worker_route.h','   s->main_loaded=0;', '   s->pump.stream.running=0;s->pump.applied=0;\n   s->main_loaded=0;')
    # Let either stream start the shared preflight.
    p=a/'worker_route.h'
    p.write_text(p.read_text().replace('active_capture(f)','(active_capture(f)||((State*)f->ctx)->play.queue.active)'))
    change(c/'stock_stream.c','    if(playback_pull(p,block)!=PB_DATA)return PB_SILENT;', '''    unsigned irq;
    __asm__ volatile("mrs %0,primask; cpsid i":"=r"(irq)::"memory");
    unsigned gen=p->generation;
    int pulled=playback_pull(p,block);
    __asm__ volatile("msr primask,%0"::"r"(irq):"memory");
    if(pulled!=PB_DATA)return PB_SILENT;''')
    change(c/'stock_stream.c','    int sent=s->write24','    if(gen!=PB_LOAD(p->generation)){*s->cache=UINT16_MAX;return PB_WAIT;}\n    int sent=s->write24')
    change(c/'usb_play.c','    if(switch_mailbox(&w->stream,want)', '    unsigned epoch=PB_LOAD(p->generation);\n    if(switch_mailbox(&w->stream,want)')
    change(c/'usb_play.c','    w->applied=p->generation;', '    if(epoch!=PB_LOAD(p->generation))return PB_WAIT;\n    w->applied=epoch;')
    change(a/'integration_hooks.py',"(5,0x080228d7,", "(6,0x080228e3,'class_out4486'),(5,0x080228d7,")
    v=b/'verify_target.py'
    change(v,'0x2004e700','0x2004dd88')
    change(v,'dsp=generate(SLOTS)', '''from mixer_in import emit,BASE as pbbase,PCM
    assert len(SLOTS)==28 and SLOTS[26]==PCM
    dsp=generate(SLOTS[:26])
    assert BASE+len(dsp)<=pbbase
    dsp+=[0]*(pbbase-BASE-len(dsp))+emit()''')
    change(v,'len(changes)==21','len(changes)==22')
    change(v,'all 21','all 22')
    change(a/'dsp_link.py','    check(base in decode(words,base))','''    from mixer_in import BASE as pbbase,emit,HOOK
    from packed import generate
    from replay import SLOTS
    cap=generate(SLOTS[:26])
    check(base in decode(cap,base) and words[:len(cap)]==cap)
    check(words[pbbase-base:]==emit())
    pb=new+6+3*HOOK
    check(image[pb:pb+6]==bytes.fromhex('6df000000ffd'))
    image[pb:pb+6]=be24(0x0bf080)+be24(pbbase)''')
    change(a/'dsp_link.py','words[-3:]','cap[-3:]')
    # Additional opportunities to fill the one-block mailbox even if the
    # recording interface is closed. Same task semaphore as capture.
    change(b/'target.c',' Worker *worker=&s->w;', ''' Worker *worker=&s->w;
 if(s->play.queue.active&&worker->probe==DSP_PROBE_DONE&&
    !s->pump.stream.failed&&capture_bus_ready(s,SPI2_4486->cr1)){
   volatile uint8_t *sem=(volatile uint8_t*)(dsp+12u);
   uint8_t free=1;
   if(sem[1]==1&&__atomic_compare_exchange_n(sem,&free,0,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){
     unsigned old=s->sent_blocks;
     pb_worker(s);
     __atomic_store_n(sem,1,__ATOMIC_RELEASE);
     if(old!=s->sent_blocks)return;
   }
 }''')
