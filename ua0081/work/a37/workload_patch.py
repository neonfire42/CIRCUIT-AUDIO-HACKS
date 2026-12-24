from probe import change

STATUS = """static unsigned workload_status(State *s,uint8_t *p,unsigned command){
 if(command==92)s->workload=1;
 if(command==93)s->workload=2;
 if(command==94)s->workload=0;
 const uint8_t reply[]={240,125,67,66,95,1,s->workload,
                        s->w.phase,s->pump.stream.running,
                        s->play.queue.active,s->e.ep.g.a.board.ctl.dev.rec,247};
 for(unsigned i=0;i<sizeof(reply);i++)p[i]=reply[i];
 return sizeof(reply);
}
"""

def apply(work):
    a=work/'a16'
    change(a/'runtime.c','unsigned timing_pad; } State;',
           'unsigned timing_pad; volatile unsigned workload; unsigned workload_pad; } State;\n'
           'static int capture_work_enabled(void *ctx){return ((State*)ctx)->workload!=2;}')
    change(a/'feed.c','static int active_capture(Feed *f){',
           'static int capture_work_enabled(void *ctx);\n'
           'static int active_capture(Feed *f){\n if(!capture_work_enabled(f->ctx))return 0;')
    change(a/'class_route.h',' unsigned n=feedback?',
           ' if(!feedback&&s->workload==1){\n'
           '    s->play.pending&=~1u;\n'
           '    return arm_play(b,&s->play,0)?0:2;\n'
           ' }\n unsigned n=feedback?')
    change(work/'a37/playback_target.h',' if(g->suspended||',
           ' if(s->workload==1||g->suspended||')
    # Leave the stock-loop lifecycle responsible for stopping the capture
    # producer, but skip optional capture opportunities in playback mode.
    change(work/'a17/target.c','#ifdef AUDIO_PRIORITY33\n if(worker->phase',
           ' if(s->workload==2)return;\n#ifdef AUDIO_PRIORITY33\n if(worker->phase')
    for file in (a/'boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004dc18','0x2004dc10'))
