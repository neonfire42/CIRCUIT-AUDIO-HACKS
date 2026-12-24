#include "stock_stream.c"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t x[45];unsigned calls,fail;uint16_t cache;} Bus;
static int read24(void *ctx,unsigned addr,uint32_t *v){
    Bus *b=ctx;
    assert(addr==READY_ADDR||addr==MODE_ADDR);
    if(++b->calls==b->fail)return 0;
    *v=b->x[addr-PCM_BASE];return 1;
}
static int write24(void *ctx,unsigned addr,uint32_t v){
    Bus *b=ctx;
    assert(addr>=PCM_BASE&&addr<=READY_ADDR&&v<0x1000000);
    if(++b->calls==b->fail)return 0;
    if(addr<MODE_ADDR)assert(!b->x[44]);
    b->cache=addr+1;b->x[addr-PCM_BASE]=v;return 1;
}
int main(int argc,char **argv){
    (void)argv;
    if(argc>1){
        Bus b={0};
        StockStream s={.ctx=&b,.read24=read24,.write24=write24,.cache=&b.cache};
        Playback p={0};
        assert(switch_pb(&s,&p,1)==1);
        unsigned frame=0;
        for(unsigned ms=0;ms<1000;ms++){
            uint8_t data[196];
            unsigned n=47+ms%3;
            for(unsigned i=0;i<n;i++,frame++){
                uint16_t l=frame*173u,r=~l;
                data[i*4]=l;data[i*4+1]=l>>8;
                data[i*4+2]=r;data[i*4+3]=r>>8;
            }
            assert(playback_packet(&p,p.generation,2,data,4*n));
            for(unsigned k=0;k<1+(ms&1);k++){
                int result=pump_pb(&s,&p);
                if(ms<5){assert(result==PB_SILENT);continue;}
                assert(result==PB_SENT&&b.x[44]==1);
                for(unsigned i=0;i<43;i++){
                    putchar(b.x[i]>>16);putchar((b.x[i]>>8)&255);putchar(b.x[i]&255);
                }
                b.x[44]=0;
            }
        }
        return 0;
    }
    for(unsigned fail=0;fail<=51;fail++){
        Bus b={.fail=fail};
        StockStream s={.ctx=&b,.read24=read24,.write24=write24,.cache=&b.cache};
        Playback p={0};
        int ok=switch_pb(&s,&p,1);
        if(fail&&fail<=6){assert(ok==PB_ERROR&&s.failed);continue;}
        assert(ok==1&&b.x[43]==PLAY_ENABLE);
        uint8_t data[192];
        for(unsigned i=0;i<192;i++)data[i]=i*137u;
        for(int i=0;i<6;i++)assert(playback_packet(&p,p.generation,2,data,192));
        int r=pump_pb(&s,&p);
        assert(b.cache==UINT16_MAX);
        if(fail){
            assert(r==PB_ERROR&&s.failed&&!b.x[44]);
            assert(pump_pb(&s,&p)==PB_ERROR&&b.calls==fail);
            continue;
        }
        assert(r==PB_SENT&&b.x[44]==1&&b.calls==51);
        for(unsigned i=0;i<129;i++)
            assert(((b.x[i/3]>>(16-8*(i%3)))&255)==(i==128?0:data[i^1]));
        assert(pump_pb(&s,&p)==PB_WAIT&&p.tail==32);
        b.x[44]=0;assert(pump_pb(&s,&p)==PB_SENT&&p.tail==64);
        assert(switch_pb(&s,&p,0)==1&&!b.x[43]&&!b.x[44]&&!p.active);
    }
    puts("Stock mailbox framing, busy/disable and 51 injected failures passed");
}
