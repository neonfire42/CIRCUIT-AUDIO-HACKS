/* Zero-screen all possible writes from the wider DSP producer before arming.
   This detects pre-existing state and does not establish memory ownership. */
enum {
 DSP_PROBE_BATCH=24,
 DSP_PROBE_WORDS=(0x37f4-0x3400)+(0x3e90-0x3d80),
 DSP_PROBE_SWEEP=(DSP_PROBE_WORDS+DSP_PROBE_BATCH-1)/DSP_PROBE_BATCH,
 DSP_PROBE_DONE=2*DSP_PROBE_SWEEP
};
_Static_assert(DSP_PROBE_DONE<127,"probe marker must fit MIDI reply");

static int probe_wide_windows(Feed *feed,unsigned pass){
 unsigned first=(pass%DSP_PROBE_SWEEP)*DSP_PROBE_BATCH;
 unsigned next=first+DSP_PROBE_BATCH;
 for(unsigned index=first;index<next&&index<DSP_PROBE_WORDS;index++){
   const unsigned first_window=0x37f4-0x3400;
   unsigned address=index<first_window?0x3400+index:0x3d80+index-first_window;
   uint32_t value;
   if(!feed->read24(feed->ctx,address,&value)||value)return 0;
 }
 return 1;
}
