from probe import change

def apply(work):
    runtime=work/'a16/runtime.c'
    change(runtime,''' /* Complete the address phase before DMA clocks the first reply. */
 if(!spi_capture_exchange(bus,cmd,discard)||!capture_spi2_idle()){''',''' /* Poll the address and first full reply under the same selection.
    pb_exchange gives the DSP the stock reader's per-word pacing. */
 const uint8_t reply[3]={0x40,0,0};
 if(!spi_capture_exchange(bus,cmd,discard)||!capture_spi2_idle()||
    !pb_exchange(bus,reply,d->rx+3)||!capture_spi2_idle()){''')
    change(runtime,'(iface,d->rx,d->tx,132);','(iface,d->rx+6,d->tx,126);')
    change(runtime,'''       if(late||ticks>period/2)return 2;
       /* Read the affected word by its explicit address. Keep the
          remaining 126 DMA bytes untouched for qualification. */
       uint32_t first_word;
       if(!spi_read4486(bus->timing,addr,&first_word))return -1;
       d->rx[3]=first_word>>16;
       d->rx[4]=first_word>>8;
       d->rx[5]=first_word;
       return 1;''','''       return late||ticks>period/2?2:1;''')
    # Report the in-transaction first reply distinctly from the addressed
    # read. Disagreement still keeps the DMA block out of the queue.
