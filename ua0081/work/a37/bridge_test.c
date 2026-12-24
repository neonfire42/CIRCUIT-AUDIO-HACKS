/* Serialize the staged DSP mailbox for instruction-model replay. */
#include "duplex_model.c"
#include <stdio.h>
#include <assert.h>
int main(void){
    Device d={.ports={0x82,2,0x83}};
    uint8_t usb[196],capture[129]={0},out[128];
    set_alt(&d,4,1);
    unsigned source=0;
    for(unsigned tick=0;tick<1000;tick++){
        unsigned frames=47+tick%3;
        for(unsigned i=0;i<frames;i++,source++){
            uint16_t left=source*173u,right=~left;
            usb[4*i]=left;usb[4*i+1]=left>>8;
            usb[4*i+2]=right;usb[4*i+3]=right>>8;
        }
        assert(usb_out(&d,2,usb,4*frames));
        if(!d.ready)continue;
        for(unsigned j=0;j<1+(tick&1);j++){
            Exchange e;
            InputBlock block;
            start_block(&e,&d);
            assert(e.source==USB_AUDIO);
            for(unsigned i=0;i<64;i++)assert(exchange_word(&e,i,capture));
            assert(finish_block(&e,1,&block,out));
            for(unsigned i=0;i<64;i++){
                unsigned v=block.mono[i%2][i/2];
                putchar(v>>16);putchar((v>>8)&255);putchar(v&255);
            }
        }
    }
}
