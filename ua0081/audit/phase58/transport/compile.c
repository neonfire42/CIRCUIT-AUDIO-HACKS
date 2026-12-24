#include "control.h"
int init(DxBinding *b,DxControl *c,DxDma *d,volatile uint16_t *cache){return dc_bind(b,c,d,cache);}
int run(DxBinding *b,unsigned slot,const uint8_t *tx,uint8_t *rx){return dx_run(b,slot,tx,rx);}
