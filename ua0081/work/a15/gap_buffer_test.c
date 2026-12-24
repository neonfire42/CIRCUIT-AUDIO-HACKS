/* Host-only test for the wider ARM buffer. The installed build uses the
   default profile. The DSP RAM for this profile has not been allocated. */
#define AUDIO_QUEUE_FRAMES 768
#define AUDIO_PRIME_FRAMES 640
#define AUDIO_LOW_WATERMARK 608
#define AUDIO_HIGH_WATERMARK 736
#include "tracks_usb.c"
#include <assert.h>
#include <stdio.h>

static uint32_t produced, consumed;

static void feed(Device *device){
 int16_t samples[64];
 for(unsigned i=0;i<64;i++)samples[i]=(int16_t)(uint16_t)(++produced*31337u);
 assert(record32(device,samples));
}

static void drain(Device *device){
 uint8_t packet[196];
 unsigned size=usb_in(device,0x82,packet,sizeof packet);
 assert(size==188||size==192||size==196);
 for(unsigned i=0;i<size;i+=2){
   uint16_t sample=(uint16_t)(packet[i]|(uint16_t)packet[i+1]<<8);
   assert(sample==(uint16_t)(++consumed*31337u));
 }
 assert(!device->q.missing_frames&&!device->q.fault);
}

int main(void){
 Device device={.ports={.in=0x82}};
 assert(set_alt(&device,3,1));
 assert(tone_valid(&device));
 for(unsigned i=0;i<AUDIO_PRIME_FRAMES/32-1;i++)feed(&device);
 uint8_t packet[196];
 assert(!usb_in(&device,0x82,packet,sizeof packet));
 feed(&device);
 for(unsigned ms=0;ms<60;ms++){
   drain(&device);
   /* Eleven USB requests with no completed ARM reads, then catch up. */
   if(ms>=11)while(device.q.ic<=AUDIO_PRIME_FRAMES-32)feed(&device);
 }
 assert(produced-consumed==device.q.ic*2&&device.rec==2);
 puts("11 ms read stall: all received USB samples remained ordered, with no inserted silence");
}
