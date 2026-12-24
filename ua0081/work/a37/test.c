#include "inputs.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    Device d = {.ports={0x82,2,0x83}};
    InputBlock analog, b, zero={0};
    memset(&analog,0x33,sizeof analog);
    b=analog;
    assert(select_inputs(&d,&b)==ANALOG && !memcmp(&b,&analog,sizeof b));
    assert(set_alt(&d,3,1) && set_alt(&d,4,1));
    int16_t rec[64]={123,-123};
    for(int i=0;i<6;i++) assert(record32(&d,rec));
    unsigned sent=0, got=0;
    uint8_t p[196];
    for(unsigned packet=0;packet<1370;packet++){
        unsigned n=47+packet%3;
        for(unsigned i=0;i<n;i++,sent++){
            uint16_t l=sent, r=~l;
            p[4*i]=l; p[4*i+1]=l>>8;
            p[4*i+2]=r; p[4*i+3]=r>>8;
        }
        assert(usb_out(&d,2,p,4*n));
        if(packet<4){
            b=analog;
            assert(select_inputs(&d,&b)==USB_MUTED && !memcmp(&b,&zero,sizeof b));
            continue;
        }
        while(sent-got>=160){
            assert(select_inputs(&d,&b)==USB_AUDIO);
            for(unsigned i=0;i<32;i++,got++){
                assert(b.mono[0][i]==(got&65535u)*256);
                assert(b.mono[1][i]==((~got)&65535u)*256);
            }
        }
    }
    assert(got>=65536);
    while(d.q.oc>=32) assert(select_inputs(&d,&b)==USB_AUDIO);
    b=analog;
    assert(select_inputs(&d,&b)==USB_MUTED && !memcmp(&b,&zero,sizeof b));
    assert(usb_out(&d,2,p,192) && !usb_out(&d,2,p,191) && !d.q.oc);
    assert(usb_out(&d,2,p,192) && set_alt(&d,4,0) && !d.q.oc);
    b=analog;
    assert(select_inputs(&d,&b)==ANALOG && !memcmp(&b,&analog,sizeof b));
    assert(usb_in(&d,0x82,p,sizeof p)==192 && p[0]==123 && p[2]==133);
    printf("%u stereo frames verified, switching and capture queue OK\n",got);
}
