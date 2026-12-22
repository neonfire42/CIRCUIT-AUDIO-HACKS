/* Offline replay uses the same slot addresses as the DSP writer model.
   Both windows still require a live ownership check before writes. */
enum { DSP_CAPTURE_SLOTS=28 };
static inline unsigned slot_payload(unsigned slot){
 unsigned stride=DSP_PACKED_WORDS+1;
 if(slot<23)return 0x3400+slot*stride;
 return 0x3d90+(slot-23)*stride;
}
static inline unsigned slot_ready(unsigned slot){
 return slot_payload(slot)+DSP_PACKED_WORDS;
}

static inline int wide_ready_address(unsigned address){
 unsigned stride=DSP_PACKED_WORDS+1;
 unsigned base=address<0x3d90?0x3400:0x3d90;
 unsigned first=base+DSP_PACKED_WORDS;
 unsigned last=slot_ready(base==0x3400?22:DSP_CAPTURE_SLOTS-1);
 return address>=first&&address<=last&&!((address-first)%stride);
}
