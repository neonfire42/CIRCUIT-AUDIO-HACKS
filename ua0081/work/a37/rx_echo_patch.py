from probe import change

def apply(work):
    runtime=work/'a16/runtime.c'
    # Capture 129 bytes at RX offset 6. Grow in units of the required
    # alignment, keeping the mismatch diagnostics outside the DMA range.
    change(runtime,'rx[132];','rx[164];')
    change(runtime,'sizeof(DmaCapture)==352','sizeof(DmaCapture)==384')
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004da38','0x2004da18'))
    change(runtime,'(iface,d->rx+6,d->tx,126);','(iface,d->rx+6,d->tx,129);')
    change(runtime,' d->rx[131]=255;',' d->rx[134]=255;')
    change(runtime,'''    int result=decide_dma(d,bytes,reference,transfer);''','''    if(transfer==1){
       /* Keep the polled first word and the first DMA word. Remove the
          intervening command pattern only at the observed position. */
       if(d->rx[9]==0x40&&d->rx[10]==0&&d->rx[11]==0){
          for(unsigned i=9;i<132;i++)d->rx[i]=d->rx[i+3];
       }else{
          d->reason=7;d->fallback++;
          transfer=0;
       }
    }
    int result=decide_dma(d,bytes,reference,transfer);''')
