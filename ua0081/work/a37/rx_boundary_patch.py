from probe import change
from rx_prefix_patch import STATUS as PREFIX_STATUS

STATUS = PREFIX_STATUS.replace('i<24','i<6').replace('i<10','i<3')

def apply(work):
    runtime=work/'a16/runtime.c'
    change(runtime,''' /* Poll the address and first full reply under the same selection.
    pb_exchange gives the DSP the stock reader's per-word pacing. */
 const uint8_t reply[3]={0x40,0,0};
 if(!spi_capture_exchange(bus,cmd,discard)||!capture_spi2_idle()||
    !pb_exchange(bus,reply,d->rx+3)||!capture_spi2_idle()){''',''' /* Poll only the address. The one-word DMA reply starts with the
    same chip selection and no previous read command in this transaction. */
 if(!spi_capture_exchange(bus,cmd,discard)||!capture_spi2_idle()){''')
    change(runtime,'(iface,d->rx+6,d->tx,12);','(iface,d->rx+3,d->tx,3);')
    change(runtime,' for(unsigned i=6;i<18;i++)d->rx[i]=255;',
           ' for(unsigned i=3;i<6;i++)d->rx[i]=255;')
    change(runtime,'       const uint8_t *raw=d->rx+6;',
           '       const uint8_t *raw=d->rx+3;')
    change(runtime,'''          for(unsigned i=0;i<12;i++){
             s->rx_prefix[i]=bytes[i+3];
             s->rx_prefix[i+12]=raw[i];
          }
          for(unsigned offset=0;offset<10;offset++){
             unsigned score=0;
             for(unsigned i=0;i<12-offset;i++)score+=bytes[i+3]==raw[i+offset];''','''          for(unsigned i=0;i<3;i++){
             s->rx_prefix[i]=bytes[i];
             s->rx_prefix[i+3]=raw[i];
          }
          for(unsigned offset=0;offset<3;offset++){
             unsigned score=0;
             for(unsigned i=0;i<3-offset;i++)score+=bytes[i]==raw[i+offset];''')
