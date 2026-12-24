from probe import change

def apply(work):
    for file in (work/'a16/boot_region.h',work/'a17/verify_target.py'):
        file.write_text(file.read_text().replace('0x2004dc20','0x2004dc18'))
    pipeline=work/'a37/tx_pipeline.h'
    change(pipeline,'data[2][132]','data[2][136]')
    change(pipeline,'==296','==304')
    transfer=work/'a37/tx_dma.h'
    change(transfer,'uint8_t *bytes){','uint8_t *bytes,unsigned length){')
    change(transfer,'(iface,bytes,129);','(iface,bytes,length);')
    change(transfer,'   int rc=tx_dma(s,bytes);','''   /* Only qualified blocks may publish in the DMA transfer. Periodic
      readback must happen before READY is exposed to the DSP. */
   int inline_commit=t->mode==1 && (t->writes&4095u)!=0;
   if(inline_commit){
      bytes[129]=(PLAY_ENABLE>>16)&255;
      bytes[130]=(PLAY_ENABLE>>8)&255;
      bytes[131]=PLAY_ENABLE&255;
      bytes[132]=bytes[133]=0;
      bytes[134]=1;
   }
   int rc=tx_dma(s,bytes,inline_commit?135:129);''')
    change(transfer,'if(t->mode==1){t->writes++;return 1;}','if(t->mode==1){t->writes++;return inline_commit?2:1;}')
    # Check the generation while IRQs are masked immediately before launch.
    # A close during DMA can still retire the already-started block.
    change(transfer,'unsigned length){','unsigned length,unsigned generation){')
    change(transfer,' if(sem[0]!=1||sem[2]!=1||!capture_spi2_idle()){',''' if(s->play.queue.generation!=generation||!s->play.queue.active||
    sem[0]!=1||sem[2]!=1||!capture_spi2_idle()){''')
    change(transfer,'uint8_t block[64][3]){','uint8_t block[64][3],unsigned generation){')
    change(transfer,'inline_commit?135:129);','inline_commit?135:129,generation);')
    change(transfer,'   if(rc<0)return -1;','   if(rc<0)return -1;\n   if(!rc&&generation!=PB_LOAD(s->play.queue.generation))return 3;')
    stream=work/'a37/stock_stream.c'
    change(stream,'uint8_t [64][3]);','uint8_t [64][3],unsigned);')
    change(stream,'tx_payload(s,block);','tx_payload(s,block,gen);')
    change(stream,'    if(fast<0)return fault_pb(s);','''    if(fast<0)return fault_pb(s);
    if(fast==2)return PB_SENT;
    if(fast==3)return PB_WAIT;''')
