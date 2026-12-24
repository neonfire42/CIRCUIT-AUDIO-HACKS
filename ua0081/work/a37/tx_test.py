from pathlib import Path
import re,tempfile,subprocess
here=Path(__file__).resolve().parent
def src(name):return (here/name).read_text()
mock=src('dma_check_live.py').split("mock=r'''")[1].split("static void launch")[0].split("static unsigned addressed")[0]
mock=mock.replace(',mock_ticks=200000,stuck,cache_on,starts',',stuck,cache_on,starts')
mock=re.sub(r'static unsigned (timer_forward|slot_payload).*','',mock)
mock+="""
#include "stock_stream.c"
#include "tx_pipeline.h"
typedef struct {TxPipeline tx;struct {Playback queue;} play;struct {unsigned timing;} w;} State;
typedef struct {int a,b;} DspSpiMmio;
typedef struct {DspSpiMmio mmio;unsigned period;struct {unsigned cycle_limit;}poll;unsigned *timing;} CaptureSpi;
#define DMA_REG(a) mock_reg(a)
#define SPI2_4486 1
#define DWT_CYCLES_4486 2
static unsigned corrupt,fall;
static uint8_t mem[129];
static int spi_capture_begin(CaptureSpi *p){np=0;return !!p;}
static int spi_capture_exchange(CaptureSpi *p,uint8_t *cmd,uint8_t *r){
 assert(p&&r&&!cmd[0]&&cmd[1]*256+cmd[2]==PCM_BASE);return 1;
}
static int spi_capture_end(CaptureSpi *p){return !!p;}
static void launch(uintptr_t iface,uint8_t *tx,unsigned n){
 assert(iface==0x20001200&&n==129&&np==1&&pins[0]==0x080291b9u);
 for(unsigned i=0;i<n;i++)mem[i]=tx[i];
 starts++;if(stuck)counters[2]=0;
}
static int spi_read4486(unsigned *timing,unsigned a,uint32_t *v){
 unsigned i=(a-PCM_BASE)*3;assert(timing&&i<129);
 *v=((mem[i]<<16)|(mem[i+1]<<8)|mem[i+2])^(corrupt==a);return 1;
}
static int pb_payload(StockStream *s,uint8_t b[64][3]){
 assert(s);for(unsigned i=0;i<128;i++)assert(b[i/2][1+i%2]==mem[i]);fall++;return 1;
}
"""
h=src('dma_capture.h')
h=h[h.index('static int dma_handle_ok'):h.index('static int dma_transfer')]+src('tx_dma.h')
h=re.sub(r'__asm__ volatile\(.*?\);','(void)0;',h)
h=h.replace('unsigned mask,exception,priority;', 'unsigned mask=0,exception=0,priority=0;').replace('volatile uint8_t *sem=(volatile uint8_t*)iface;', 'volatile uint8_t *sem=counters;').replace('((void(*)(uintptr_t,uint8_t*,unsigned))0x080377dfu)','launch')
test="""
int main(void){
 State s={0};StockStream bus={.ctx=&s};Playback *p=&s.play.queue;TxPipeline *t=&s.tx;
 uint8_t bytes[192],scratch[64][3];
 playback_alt(p,1);
 for(unsigned j=0;j<4097;j++){
    while(p->head-p->tail<256){
       for(unsigned i=0;i<192;i++)bytes[i]=(p->head*4+i)*17u;
       assert(playback_packet(p,p->generation,2,bytes,192));
    }
    assert(tx_take(t,p,scratch)==PB_DATA);
    if(j==4096)corrupt=PCM_BASE+42;
    assert(tx_payload(&bus,scratch)==1);
    for(unsigned i=0;i<128;i++)assert(mem[i]==(uint8_t)((128*j+(i^1))*17u));
    assert(!mem[128]&&np==3);
 }
 assert(t->hits==4096&&t->writes==4096&&t->mode==2&&fall==1);
 playback_alt(p,0);playback_alt(p,1);
 assert(tx_take(t,p,scratch)==PB_MUTE&&!t->valid);
 t->mode=0;cache_on=1;assert(!tx_dma(&s,t->data[0])&&t->mode==3);
 cache_on=0;t->mode=0;stuck=1;
 assert(tx_dma(&s,t->data[0])<0&&t->mode==4);
 assert(tx_payload(&bus,scratch)==-1&&starts==4098);
 puts("4097 blocks, 4096 preview hits, mismatch fallback, restart, cache and stuck IRQ passed");
}
"""
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)/'tx.c';p.write_text(mock+h+test)
 subprocess.run(['clang','-I',str(here),'-O2','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',str(p),'-o',tmp+'/tx'],check=True)
 subprocess.run([tmp+'/tx'],check=True)
