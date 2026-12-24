static unsigned active[256],count,blocked;
static uint32_t open_ep(void *c,uint8_t e,uint8_t type,uint16_t size){
 assert(c&&type==1&&size&&!active[e]);active[e]=1;return 0;
}
static uint32_t close_ep(void *c,uint8_t e){
 assert(c&&active[e]);active[e]=0;return 0;
}
static uint32_t flush_ep(void *c,uint8_t e){assert(c&&(e&128));return 0;}
static uint32_t fifo(void *c,uint8_t e,uint16_t n){assert(c&&e&&n);return 0;}
static uint32_t io(void *c,uint8_t e,uint8_t *p,uint32_t n){
 assert(c&&active[e]&&p&&n);count++;return 0;
}
static uint32_t rx(void *c,uint8_t e){assert(c&&e==2);return 192;}
static int quiet(void *c,uint8_t e){assert(c&&active[e]);return e!=blocked;}
static int cancel_status;
static int cancel(void *c,uint8_t e){assert(c&&active[e]);return cancel_status;}
