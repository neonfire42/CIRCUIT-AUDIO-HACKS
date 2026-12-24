/* Offline candidate binding. No startup writes or live callbacks installed. */
#include "service.c"
typedef struct { Engine e; Worker w; _Alignas(4) uint8_t config[276]; } State;
const unsigned state_bytes=sizeof(State);
/* Publish the extended descriptor only for a confirmed MIDI-only template.
   A shared storage interface on EP2 must keep its original descriptor. */
const uint8_t *candidate_descriptor(State *s,const uint8_t *stock,uint16_t *len){
 if(!s||!stock||!len||*len!=94||stock[4]!=2)return stock;
 for(unsigned i=0;i<94;i++)s->config[i]=stock[i];
 Ports p;
 unsigned n=extend_config(s->config,94,sizeof s->config,&p);
 if(!n||!matches(s->config,n))return stock;
 *len=(uint16_t)n;
 return s->config;
}
