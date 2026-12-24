/* Stereo only. Call from a serialized worker, never from a USB ISR.
   DSP must be reset and initialized before the first slot is consumed.
   Platform owns the DSP semaphore and USB critical sections. */
#include "cancel.c"
_Static_assert(CAP==2,"packed stereo reader requires CAP=2");
typedef struct {
 Engine *engine;
 void *ctx;
 int (*read24)(void*,unsigned,uint32_t*);
 int (*ack)(void*,unsigned);
 void (*lock)(void*);
 void (*unlock)(void*);
 unsigned slot,halt,blocks,discarded;
 int16_t pcm[64];
} Feed;
static int broken(Feed *f){f->halt=1;return -1;}
static int active_capture(Feed *f){
 Gate *g=&f->engine->ep.g;
 return !g->suspended&&f->engine->ep.owned&&!g->a.board.failed&&g->stopping!=3&&
 g->a.board.ctl.configured&&g->a.board.ctl.dev.rec;
}
int feed_bound(Feed *f,unsigned expected,int check_epoch){
 if(f->halt)return -1;
 Control *c=&f->engine->ep.g.a.board.ctl;
 f->lock(f->ctx);
 unsigned epoch=c->epoch[0];
 int wanted=active_capture(f)&&c->dev.q.ic<=N-32;
 f->unlock(f->ctx);
 if(check_epoch&&epoch!=expected)return broken(f);
 if(!wanted)return 0;
 unsigned flag=0x3d83+f->slot,base=0x3d90+64*f->slot;
 uint32_t v;
 if(!f->read24(f->ctx,0x3d82,&v)||v)return broken(f);
 if(!f->read24(f->ctx,flag,&v)||v>1)return broken(f);
 if(!v)return 0;
 uint8_t high=0;
 for(unsigned k=0;k<43;k++){
   if(!f->read24(f->ctx,base+k,&v)||v>0xffffff)return broken(f);
   for(unsigned j=0;j<3;j++){
     unsigned i=3*k+j;
     uint8_t x=v>>(16-8*j);
     if(i==128){if(x)return broken(f);}
     else if(i&1)f->pcm[i/2]=(int16_t)(high*256+x);
     else high=x;
   }
 }
 if(!f->ack(f->ctx,flag))return broken(f);
 f->slot=(f->slot+1)&3;
 f->lock(f->ctx);
 int valid=active_capture(f)&&epoch==c->epoch[0];
 int sent=valid&&record32(&c->dev,f->pcm);
 f->unlock(f->ctx);
 if(!sent){f->discarded++;return broken(f);}
 f->blocks++;return 1;
}

int feed_block(Feed *f){return feed_bound(f,0,0);}
