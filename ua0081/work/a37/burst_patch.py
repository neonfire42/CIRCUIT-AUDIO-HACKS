from probe import change,here
def apply(w):
    a=w/'a16';b=w/'a17';c=w/'a37'
    for f in (a/'boot_region.h',b/'verify_target.py'):f.write_text(f.read_text().replace('0x2004dd88','0x2004dd80'))
    change(a/'runtime.c','unsigned sent_blocks;', 'unsigned sent_blocks,burst_state,burst_blocks;')
    change(a/'worker_route.h','s->pump.stream.running=0;', 's->burst_state=0;s->pump.stream.running=0;')
    change(c/'stock_stream.c','int pump_pb(', 'static int pb_payload(StockStream *,uint8_t [64][3]);\nint pump_pb(')
    change(c/'stock_stream.c','    uint32_t word=0;', '''    int fast=pb_payload(s,block);
    if(fast<0)return fault_pb(s);
    if(!fast){
    uint32_t word=0;''')
    change(c/'stock_stream.c','    /* Only publish', '    }\n    /* Only publish')
    short=(b/'short_reply.h').read_text()
    short=short[short.index('__attribute__'):short.index('#ifdef AUDIO_DIRECT36\n/* Both')]
    short=short.split('#else')[0]+short.split('#endif',1)[1]
    short=short.replace('short_exchange','pb_exchange').replace(' if(tx[0]!=0x40)return spi_capture_exchange(ctx,tx,rx);','')
    short=short.replace('SHORT_STATUS()', '(regs->sr)').replace('SHORT_SEND(tx[i])','(*data=tx[i])').replace('SHORT_GET()', '(*data)')
    assert 'spi_capture_exchange' not in short
    change(a/'runtime.c','#include "worker_route.h"', '#include "worker_route.h"\n'+short+'\n#include "../a37/burst_write.h"')
