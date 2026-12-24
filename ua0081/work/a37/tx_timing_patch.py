from probe import change,here

def apply(work):
    runtime=work/'a16/runtime.c'
    source=(here/'tx_timing.h').read_text()
    types,functions=source.split('static void tx_record_timing',1)
    change(runtime,'typedef struct { volatile uint32_t head_guard;',types+'typedef struct { volatile uint32_t head_guard;')
    change(runtime,'TxPipeline tx; } State;', 'TxPipeline tx; TxTiming tx_timing; } State;')
    change(runtime,'#include "../a37/tx_dma.h"', 'static void tx_record_timing'+functions+'\n#include "../a37/tx_dma.h"')
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004dc58','0x2004dc38'))
    transfer=work/'a37/tx_dma.h'
    change(transfer,' TxPipeline *t=&s->tx;\n unsigned mask', ''' TxPipeline *t=&s->tx;
 unsigned sample=!(t->writes&63u)&&s->tx_timing.samples<100000;
 unsigned started=sample?service_time():0;
 unsigned start=sample?CAPTURE_SYSTICK_VALUE:0;
 unsigned mask''')
    change(transfer,' tx_preview(t,&s->play.queue);', ''' unsigned launched=sample?CAPTURE_SYSTICK_VALUE:0;
 tx_preview(t,&s->play.queue);
 unsigned prepared=sample?CAPTURE_SYSTICK_VALUE:0;''')
    change(transfer,'      return 1;', '''      if(sample){
         unsigned retired=CAPTURE_SYSTICK_VALUE;
         tx_record_timing(&s->tx_timing,b.period,start,launched,prepared,retired,
                          service_time()-started);
      }
      return 1;''')
