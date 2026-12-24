from probe import change
from rx_prefix_patch import STATUS as PREFIX_STATUS

STATUS = PREFIX_STATUS.replace('i<24','i<12').replace('i<10','i<6')

def apply(work):
    runtime=work/'a16/runtime.c'
    change(runtime,'(iface,d->rx+3,d->tx,3);','(iface,d->rx+3,d->tx,6);')
    change(runtime,'i=3;i<6;i++)d->rx[i]=255;','i=3;i<9;i++)d->rx[i]=255;')
    change(runtime,' if(!d->reason&&!d->attempts){',''' /* Wait for identifiable words rather than spending the one-shot
    probe on silence or a repeated byte pattern. */
 unsigned first=((unsigned)bytes[0]<<16)|((unsigned)bytes[1]<<8)|bytes[2];
 unsigned second=((unsigned)bytes[3]<<16)|((unsigned)bytes[4]<<8)|bytes[5];
 if(!d->reason&&!d->attempts&&first!=second&&second!=0x400000u&&
    (bytes[0]!=bytes[1]||bytes[1]!=bytes[2])&&
    (bytes[3]!=bytes[4]||bytes[4]!=bytes[5])){''')
    change(runtime,'''          for(unsigned i=0;i<3;i++){
             s->rx_prefix[i]=bytes[i];
             s->rx_prefix[i+3]=raw[i];
          }
          for(unsigned offset=0;offset<3;offset++){
             unsigned score=0;
             for(unsigned i=0;i<3-offset;i++)score+=bytes[i]==raw[i+offset];''','''          for(unsigned i=0;i<6;i++){
             s->rx_prefix[i]=bytes[i];
             s->rx_prefix[i+6]=raw[i];
          }
          for(unsigned offset=0;offset<6;offset++){
             unsigned score=0;
             for(unsigned i=0;i<6-offset;i++)score+=bytes[i]==raw[i+offset];''')
