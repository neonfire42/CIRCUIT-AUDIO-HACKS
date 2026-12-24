"""Compile the live transfer body against an isolated hardware double."""
from pathlib import Path
import tempfile,subprocess,re
here=Path(__file__).resolve().parent
s=(here/'dma_capture.h').read_text()
s=s.replace('#define DMA_REG(a) (*(volatile const uint32_t *)(uintptr_t)(a))','#define DMA_REG(a) mock_reg(a)')
s=s.replace('volatile uint8_t *sem=(volatile uint8_t*)iface;', 'volatile uint8_t *sem=counters;')
s=re.sub(r'__asm__ volatile\(.*?\);','(void)0;',s)
s=s.replace('uint32_t mask,exception,priority;', 'uint32_t mask=0,exception=0,priority=0;')
s=s.replace('((void(*)(uintptr_t,uint8_t*,uint8_t*,unsigned))0x080377adu)', 'launch')
mock=r'''
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define TARGET_4486
#define DSP_CAPTURE_SLOTS 28
#define CAPTURE_SYSTICK_RELOAD 215999u
#define CAPTURE_SYSTICK_VALUE mock_ticks
#define DSP_WRITE_ADDRESS_4486 (&cache)
#define SPI_STOCK_GPIO(a) pins[np++]=(a)
static unsigned pins[4],np,mock_ticks=200000,stuck,cache_on,starts;
static uint16_t cache;
static uint8_t counters[]={1,1,1};
static unsigned timer_forward(unsigned a,unsigned b,unsigned c){(void)c;return a-b;}
static int capture_spi2_idle(void){return 1;}
static unsigned slot_payload(unsigned i){return i<23?0x3400+i*44:0x3d90+(i-23)*44;}
static unsigned mock_reg(uintptr_t addr){
 switch(addr){
 case 0xe000ed14:return 0x40200|(cache_on<<16);
 case 0x40023840:return 0x1002400f;
 case 0x20000320:return 0x20001200;
 case 0x2000120c:return 0x20001100;
 case 0x20001210:return 0x20001104;
 case 0x20001100:return 0x801c398;
 case 0x20001104:return 0x801c3a0;
 case 0x801c398:return 0x40026058;
 case 0x801c3a0:return 0x40026070;
 case 0x40026060:case 0x40026078:return 0x4000380c;
 case 0x40026058:return 0x10014;
 case 0x40026070:return 0x10454;
 case 0x4002605c:case 0x40026074:return 0;
 case 0x40003800:return 0x347;
 case 0x40003804:return 0x1703;
 default:assert(0);
 }
}
static unsigned addressed;
static int spi_capture_exchange(void *bus,const uint8_t *cmd,uint8_t *discard){
 (void)discard;assert(!bus&&np==2&&!addressed&&cmd[0]==128);
 assert(cmd[1]*256u+cmd[2]==slot_payload(starts%28));addressed=1;return 1;
}
static void launch(uintptr_t iface,uint8_t *rx,uint8_t *tx,unsigned n){
 assert(iface==0x20001200&&n==129&&np==2&&addressed);
 addressed=0;
 for(unsigned i=0;i<129;i++){assert(tx[i]==(i%3?0:64));rx[i]=i==128?0:i;}
 if(stuck)counters[0]=0;
 mock_ticks-=100;starts++;
}
'''
test=r'''
int main(void){
 _Alignas(32) DmaCapture d={0};uint8_t ref[129]={0};
 cache_on=1;assert(!dma_transfer(&d,0,0)&&!np);cache_on=0;
 counters[2]=0;assert(!dma_transfer(&d,0,0)&&!np);counters[2]=1;
 for(unsigned i=0;i<128;i++)ref[i]=i;
 for(unsigned k=0;k<560;k++){
   np=0;int rc=dma_transfer(&d,k%28,0);assert(rc==1&&np==4&&cache==65535);
   assert(decide_dma(&d,ref,need_reference(&d),rc)==1);
 }
 assert(d.used==560&&d.matched==20);
 np=0;stuck=1;assert(dma_transfer(&d,0,0)==-1&&np==4);
 puts("Live C body with mock registers: 560 transfers, 28 slots, busy, cache and stuck IRQ passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 f=Path(tmp)/'target.c';f.write_text(mock+s+test)
 subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined,address',str(f),'-o',str(f.with_suffix(''))],check=True)
 subprocess.run([str(f.with_suffix(''))],check=True)
