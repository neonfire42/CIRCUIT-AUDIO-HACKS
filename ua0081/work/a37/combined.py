"""Compile and relocate duplex callback candidate. No firmware output."""
from pathlib import Path
import sys,subprocess,shutil,tempfile,struct
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'a16'))
from arm_layout import link,word
from placement import refs,plan
from startup import unpack
from mixer_in import BASE,emit,PCM
def replace(path,old,new):
    s=path.read_text()
    assert old in s,old
    path.write_text(s.replace(old,new))
def build(t,prepare=False):
    for name in ['a16','a17','a37']:
        shutil.copytree(here.parent/name,t/name,ignore=shutil.ignore_patterns('__pycache__'))
    a=t/'a16';b=t/'a17';c=t/'a37'
    stock=(here.parent/'probe/base.bin').read_bytes()
    assert word(stock,0x4a4bc+6*4)==0x80228e3
    assert stock[0x49a90:0x49a95]==bytes.fromhex('09025e0002')
    replace(b/'ring_layout.h','DSP_CAPTURE_SLOTS=28','DSP_CAPTURE_SLOTS=26')
    assert 0x3d90+3*44==PCM
    replace(c/'usb_play.c','#include "../a16/board.c"','')
    replace(a/'irq.c','#include "board.c"','#include "board.c"\n#include "../a37/usb_play.c"')
    replace(a/'ep0.c','sizeof extension','sizeof duplex_descriptor')
    replace(a/'ep0.c','!=extension[i]','!=duplex_descriptor[i]')
    replace(a/'ep0.c','p[4]!=4','p[4]!=5')
    replace(a/'ep0.c','!allocate_audio(b)','!b->recv||!setup_fifos(b)')
    r=a/'runtime.c'
    replace(r,'config[193]','config[276]')
    replace(r,'saved_mask; } State;', 'saved_mask; PlaybackUSB play; PlaybackWorker pump; unsigned pad; } State;')
    replace(r,' Ports p;\n unsigned n=extend_config(s->config,94,sizeof s->config,&p);',' unsigned n=duplex_config(s->config,sizeof s->config,stock);')
    replace(r,'i==2?193:i==4?4:ref[i]','i==2?20:i==3?1:i==4?5:ref[i]')
    replace(r,'sizeof extension','sizeof duplex_descriptor')
    replace(r,'!=extension[i]','!=duplex_descriptor[i]')
    replace(a/'boot_region.h','0x2004e700','0x2004dd88')
    route=a/'class_route.h'
    replace(route,' int rc=engine_setup', ''' EP0 *e=&s->e.ep;
 Board *b=&e->g.a.board;
 if(e->owned&&usb==b->usb&&(q[0]&31)==1&&q[4]==4){
   if(e->g.suspended||e->g.stopping||!b->ctl.configured)return reject(e);
   if(q[0]==129&&!q[1]&&!q[2]&&!q[3]&&!q[5]&&q[6]==2&&!q[7]){
     e->response[0]=e->response[1]=0;
     return e->data(usb,e->response,2)?reject(e):0;
   }
   int result=play_setup(b,&s->play,q,e->response);
   if(result==ACK)return 0;
   if(result==SEND&&!e->data(usb,e->response,1))return 0;
   return reject(e);
 }
 int rc=engine_setup''')
    replace(route,'int route_in(','''/* Candidate requires a proven drain fence prior to reusing either endpoint. */
static int play_callback(State *s,void *usb,unsigned feedback){
 AudioIRQ *a=&s->e.ep.g.a;
 Board *b=&a->board;
 if(!s->e.ep.owned||usb!=b->usb||s->e.ep.g.suspended||!a->rx_count)return 2;
 unsigned n=feedback?3:a->rx_count(usb,2);
 return play_complete(b,&s->play,feedback?PB_FB:PB_OUT,s->play.tag[feedback],n)==ACK?0:2;
}
int class_out4486(void *usb,uint8_t num);
int route_in(''')
    replace(route,' int rc=engine_irq',' if(num==3)return play_callback(s,usb,1);\n int rc=engine_irq')
    replace(route,'int class_in4486(','''int class_out4486(void *usb,uint8_t num){
 State *s=bound_state();
 if(s&&s->advertised&&num==2)return play_callback(s,usb,0);
 return ((InFallback)0x080228e3u)(usb,num);
}
int class_in4486(''')
    import fence;fence.install(a,c)
    if prepare:return
    flags='A18_LOW_OVERHEAD A19_SPI_DIAGNOSTIC A20_FENCE_RECHECK A21_PROGRESS_TIMEOUT AUDIO_BURST_PROBE AUDIO_STREAM_BURST AUDIO_LEAN AUDIO_YIELD AUDIO_SHORT_REPLY AUDIO_DIRECT36 AUDIO_PRIORITY33 AUDIO_YIELD32 AUDIO_PACE30 AUDIO_GUARDED29'
    slot=(0x8010000+len(stock)+15)&~15
    arm=(slot+6+3*(BASE+len(emit()))+15)&~15
    obj=t/'combined.o'
    subprocess.run(['clang','-target','arm-none-eabi','-mcpu=cortex-m7','-mthumb','-ffreestanding','-O2','-Wall','-Wextra','-Werror','-mno-movt',f'-DCAPTURE_SLOT={slot}',*['-D'+f for f in flags.split()],'-c',str(b/'target.c'),'-o',str(obj)],check=True)
    code,symbols,n=link(obj.read_bytes(),arm)
    size=word(code,symbols['state_bytes']-arm)+8
    lo=0x2004fd48-size
    assert lo==0x2004dd88 and not lo%8
    heap=int(plan(stock,1856)['heap_limit'],16)
    assert not refs(unpack(stock),lo,0x2004fd48)
    assert lo-heap>=4096 and arm+len(code)<=0x8080000
    for name in ('class_out4486','class_in4486','class_setup4486','play_service'):
        assert arm<=symbols[name]<arm+len(code)
    print('RAM',size,'heap-to-stack gap',lo-heap,'flash margin',0x8080000-arm-len(code),'relocations',n)
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:build(Path(tmp))
