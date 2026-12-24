from probe import change

def apply(w):
 for f in (w/'a16/boot_region.h',w/'a17/verify_target.py'):
  f.write_text(f.read_text().replace('0x2004dbc8','0x2004dbb0'))
 p=w/'a37/usb_play.c'
 change(p,'out_stale,opens,closes;','out_stale,opens,closes;\n unsigned sampled,nonzero,peak,last_word,disagree,sample_bytes;')
 change(p,' int ok=playback_packet',''' unsigned sample=(u->out_done&127u)==0 && bytes>=188 && bytes<=196 && !(bytes&3u);
 unsigned peak=0;
 if(sample){
   for(unsigned j=0;j<bytes;j+=2){
     unsigned v=(unsigned)u->packet[j]|((unsigned)u->packet[j+1]<<8);
     unsigned a=v>=32768u?65536u-v:v;
     if(a>peak)peak=a;
   }
   u->sampled++;u->sample_bytes+=bytes;u->nonzero+=(peak!=0);
   if(peak>u->peak)u->peak=peak;
   u->last_word=(unsigned)u->packet[0]|((unsigned)u->packet[1]<<8);
 }
 int ok=playback_packet''')
 change(p,' if(!ok)u->out_reject++;',' if(sample&&peak&&u->queue.silent_packets!=quiet)u->disagree++;\n if(!ok)u->out_reject++;')
STATUS='''static unsigned signal_status(uint8_t *p){
 State *s=bound_state();if(!s)return 0;PlaybackUSB *u=&s->play;
 uint32_t v[]={u->sampled,u->nonzero,u->peak,u->last_word,u->disagree,u->sample_bytes};
 p[0]=240;p[1]=125;p[2]=67;p[3]=66;p[4]=99;p[5]=1;
 unsigned n=6;for(unsigned i=0;i<6;i++)for(unsigned j=0;j<5;j++){p[n++]=v[i]&127;v[i]>>=7;}p[n++]=247;return n;
}'''
