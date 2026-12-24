#include "duplex_model.c"
#include <assert.h>
#include <stdio.h>
int main(void){
    Device d={.ports={0x82,2,0x83}};
    uint8_t p[192],c[129]={0},out[128];
    for(unsigned i=0;i<192;i++)p[i]=(i*71+9)&255;
    for(unsigned i=0;i<128;i++)c[i]=255-i;
    for(unsigned n=0;n<=68;n++){
        Exchange e;
        InputBlock dst,zero={0};
        memset(&dst,0x77,sizeof dst);
        InputBlock original=dst;
        memset(out,0,sizeof out);
        set_alt(&d,4,n!=68);
        if(d.play)for(int i=0;i<4;i++)assert(usb_out(&d,2,p,sizeof p));
        start_block(&e,&d);
        c[128]=n==66;
        for(unsigned i=0;i<64&&i<n;i++)assert(exchange_word(&e,i,c));
        if(n==67)assert(!exchange_word(&e,1,c));
        assert(!memcmp(&dst,&original,sizeof dst));
        int ok=finish_block(&e,n!=65,&dst,out);
        assert(ok==(n==64||n==68));
        if(!ok){
            assert(!memcmp(&dst,&zero,sizeof dst));
            for(unsigned i=0;i<128;i++)assert(!out[i]);
        }else{
            assert(!memcmp(out,c,128));
            if(n==68)assert(!memcmp(&dst,&original,sizeof dst));
            else for(unsigned i=0;i<64;i++)
                assert(dst.mono[i%2][i/2]==((unsigned)p[2*i]+256u*p[2*i+1])*256);
        }
    }
    puts("Duplex model passed 69 cases including every partial block");
}
