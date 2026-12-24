/* USB Audio 1.0 fixed-rate control layer. Serialize all calls.
   Set ports from extend_config before configuring. Driver must close and
   drain an endpoint synchronously. A failed open leaves no endpoint active.
   The caller owns EP0 transfers, endpoint submission and interrupts. */
#include "tracks_usb.c"
enum Result { STALL=-1, FORWARD=0, ACK=1, SEND=2 };
typedef struct {
 Device dev;
 void *context;
 int (*open_iso)(void *,uint8_t,unsigned);
 void (*drain_close)(void *,uint8_t);
 uint32_t epoch[2];
 unsigned configured;
} Control;
static void stop_stream(Control *c,unsigned iface){
 Ports p=c->dev.ports;
 c->epoch[iface-3]++;
 if(get_alt(&c->dev,iface)){
   set_alt(&c->dev,iface,0);
   if(iface==3)c->drain_close(c->context,p.in);
   else {c->drain_close(c->context,p.out);c->drain_close(c->context,p.fb);}
 }
}
void configure(Control *c,unsigned active){
 stop_stream(c,3);stop_stream(c,4);
 c->configured=!!active;
}
static int change(Control *c,unsigned iface,unsigned alt){
 if(alt>1)return STALL;
 if(alt==(unsigned)get_alt(&c->dev,iface))return ACK;
 if(!alt){stop_stream(c,iface);return ACK;}
 Ports p=c->dev.ports;
 if(iface==3){
   if(!c->open_iso(c->context,p.in,98*CAP))return STALL;
 }else{
   if(!c->open_iso(c->context,p.out,196))return STALL;
   if(!c->open_iso(c->context,p.fb,3)){
     c->drain_close(c->context,p.out);return STALL;
   }
 }
 c->epoch[iface-3]++;
 set_alt(&c->dev,iface,1);
 return ACK;
}
/* A SEND response has one byte. Standard endpoint/device requests and
   MIDI are passed through. No controls advertised on fixed-rate terminals. */
int setup_audio(Control *c,const uint8_t q[8],uint8_t *reply){
 unsigned iface=q[4];
 if((q[0]&31)!=1||iface<2)return FORWARD;
 if(!c->configured||iface>4||q[5]||q[7]||q[3])return STALL;
 if(q[0]==0x81&&q[1]==10&&q[2]==0&&q[6]==1){
   *reply=iface==2?0:get_alt(&c->dev,iface);return SEND;
 }
 if(q[0]==1&&q[1]==11&&q[6]==0){
   if(iface==2)return q[2]?STALL:ACK;
   return change(c,iface,q[2]);
 }
 if(q[0]==0x81&&q[1]==0)return FORWARD; /* standard GET_STATUS */
 return STALL;
}
unsigned next_in(Control *c,unsigned ep,uint32_t token,uint8_t *dst,unsigned space){
 int audio=ep==c->dev.ports.in;
 if(!c->configured||(!audio&&ep!=c->dev.ports.fb)||
    token!=c->epoch[audio?0:1]||space<(audio?98u*CAP:3u))return 0;
 unsigned n=usb_in(&c->dev,ep,dst,space);
 if(!n&&audio&&c->dev.rec){
   for(unsigned i=0;i<96*CAP;i++)dst[i]=0;
   return 96*CAP;
 }
 return n;
}
int completed_out(Control *c,unsigned ep,uint32_t token,const uint8_t *src,unsigned len){
 return c->configured&&token==c->epoch[1]&&usb_out(&c->dev,ep,src,len);
}
