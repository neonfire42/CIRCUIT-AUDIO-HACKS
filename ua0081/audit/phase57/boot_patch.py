from pathlib import Path

def apply(w):
 p=w/'a16/boot_region.h'; s=p.read_text()
 def change(a,b):
  nonlocal s
  assert s.count(a)==1,a
  s=s.replace(a,b)
 change('#define REGION_MSP_LITERAL "0x2004dbb0"','#define REGION_MSP_LITERAL "0x2004d7a0"\n#define DMA_PREFIX_BASE 0x2004d7a0u\n#define DMA_PREFIX_SIZE (REGION_ADDR-DMA_PREFIX_BASE)\n_Static_assert(DMA_PREFIX_SIZE==1040,"DMA prefix size");')
 change('sp<=REGION_ADDR','sp<=DMA_PREFIX_BASE')
 change('static int can_observe(','''static uint32_t fingerprint_prefix(void){
 const volatile unsigned char *p=(const volatile unsigned char*)DMA_PREFIX_BASE;
 uint32_t v=2166136261u;
 for(unsigned i=0;i<DMA_PREFIX_SIZE;i++)v=(v^p[i])*16777619u;
 return v;
}
static int can_observe(''')
 change('uint32_t before=observe?fingerprint_region(r):0;','uint32_t before=observe?fingerprint_region(r):0;\n uint32_t prefix_before=observe?fingerprint_prefix():0;')
 change('else if(!finish_region(r,HEAP4486,sp,before))','else if(fingerprint_prefix()!=prefix_before||!finish_region(r,HEAP4486,sp,before))')
 change('   __asm__ volatile("dmb sy":::"memory");\n   *BOOT_LATCH=REGION_ADDR;', '''   volatile unsigned char *prefix=(volatile unsigned char*)DMA_PREFIX_BASE;
   for(unsigned i=0;i<DMA_PREFIX_SIZE;i++)prefix[i]=0;
   __asm__ volatile("dmb sy":::"memory");
   *BOOT_LATCH=REGION_ADDR;''')
 p.write_text(s)
 p=w/'a17/verify_target.py';s=p.read_text();assert s.count('min_ram=struct.pack(\'<I\',REGION_BASE)')==1
 s=s.replace('min_ram=struct.pack(\'<I\',REGION_BASE)',"min_ram=struct.pack('<I',0x2004d7a0)")
 s=s.replace('assert REGION_BASE-heap>=4096','assert 0x2004d7a0-heap>=4096').replace('refs(unpack(stock),REGION_BASE,REGION_END)','refs(unpack(stock),0x2004d7a0,REGION_END)').replace('{REGION_BASE-heap} bytes between heap ceiling and MSP','{0x2004d7a0-heap} bytes between heap ceiling and MSP')
 p.write_text(s)
