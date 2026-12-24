#include "ring.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    Device d={.ports={0x82,2,0x83}};
    CandidateRing ring;
    uint8_t p[192],rec[196];
    int16_t mix[64]={0};
    for(int i=0;i<48;i++){
        p[4*i]=i+1;p[4*i+1]=0;p[4*i+2]=0;p[4*i+3]=128+i;
    }
    assert(set_alt(&d,3,1)&&set_alt(&d,4,1));
    for(int i=0;i<6;i++) assert(record32(&d,mix));
    for(unsigned r=0;r<1024;r+=2){
        memset(&ring,0x55,sizeof ring);
        assert(set_alt(&d,4,1));
        for(int k=0;k<4;k++)assert(usb_out(&d,2,p,sizeof p));
        assert(route_completed_block(&d,&ring,r,(r+62)%1024)==-1);
        assert(route_completed_block(&d,&ring,r+1,(r+64)%1024)==-1);
        assert(d.q.oc==192);
        unsigned w=(r+64)%1024;
        assert(route_completed_block(&d,&ring,r,w)==USB_AUDIO);
        for(unsigned j=0;j<1024;j++){
            unsigned k=(j-r)&1023;
            uint32_t expected=k>=64?0x55555555u:k%2?(128+k/2)<<16:(1+k/2)<<8;
            assert(ring.y[j]==expected);
        }
        assert(set_alt(&d,4,1));
        assert(route_completed_block(&d,&ring,r,w)==USB_MUTED);
        for(unsigned j=0;j<64;j++) assert(!ring.y[(r+j)%1024]);
        assert(set_alt(&d,4,0));
        memset(&ring,0x55,sizeof ring);
        assert(route_completed_block(&d,&ring,r,w)==ANALOG);
        for(unsigned j=0;j<1024;j++)assert(ring.y[j]==0x55555555u);
    }
    assert(usb_in(&d,0x82,rec,sizeof rec)==192);
    puts("512 read positions passed including wrap, short blocks, mute and analog bypass");
}
