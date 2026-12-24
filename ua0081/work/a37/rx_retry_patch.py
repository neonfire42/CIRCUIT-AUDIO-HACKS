from probe import change
from rx_guard_patch import STATUS as GUARD_STATUS

STATUS = GUARD_STATUS.replace('90,1','90,2').replace('i<8','i<11')

def apply(work):
    runtime=work/'a16/runtime.c'
    change(runtime,'uint32_t rx_guard[8];','uint32_t rx_guard[16];')
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004da98','0x2004da78'))
    change(runtime, ' int reference=d->reason||need_reference(d);',
           ' int reference=d->reason||s->rx_guard[11]||need_reference(d);\n s->rx_guard[11]=0;')
    change(runtime,'''       if(!spi_read4486(t,flag,guard+6)||guard[6]!=1){
          guard[7]=2;t->burst=3;return -1;
       }
       if(guard[4]!=guard[5]){''','''       if(!spi_read4486(t,flag,guard+6)){
          guard[7]=2;t->burst=3;return -1;
       }
       if(guard[6]!=1){
          /* The previous read completed electrically. Retry with a new
             address phase. A failed SPI transaction is never retried. */
          guard[8]++;
          guard[9]=guard[6];
          guard[10]=UINT32_MAX;
          if(!spi_read4486(t,flag,guard+10)||guard[10]!=1){
             guard[7]=2;t->burst=3;return -1;
          }
          /* The reference was already checked while READY was 1. Keep
             that block and require a reference check on the next slot. */
          guard[7]=6;
          guard[11]=1;
          return decode_burst_pcm(bytes,f->pcm)?1:-1;
       }
       if(guard[4]!=guard[5]){''')
