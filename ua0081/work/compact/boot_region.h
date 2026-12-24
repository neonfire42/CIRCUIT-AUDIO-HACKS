/* Candidate region only. No production reservation has been established. */
typedef struct { State state; volatile uint32_t end_a,end_b; } Region;
#define REGION_ADDR 0x20044e60u
#define REGION_END 0x20045560u
#define GUARD_A 0xc74138beu
#define GUARD_B 0x38bec741u
static int heap_bounds(const volatile uint32_t *h){
 return h[0]==0x20006a58u&&h[1]==0x20044e58u&&
        h[2]>=h[0]&&h[2]<=h[1]&&!(h[2]&3);
}
/* Read twice across stock constructors before writing any capture state.
   This detects changes during that interval only, not future DMA or stack use. */
static uint32_t fingerprint_region(const Region *r){
 const volatile unsigned char *p=(const volatile unsigned char*)r;
 uint32_t v=2166136261u;
 for(unsigned i=0;i<sizeof *r;i++)v=(v^p[i])*16777619u;
 return v;
}
static int can_observe(const volatile uint32_t *h,uintptr_t sp){
 return heap_bounds(h)&&h[2]==h[0]&&sp>=REGION_END+4096u&&sp<=0x20050000u;
}
static int finish_region(Region *r,const volatile uint32_t *h,uintptr_t sp,uint32_t before){
 if(!r||!heap_bounds(h))return 0;
 if(sp<REGION_END+4096u||sp>0x20050000u||fingerprint_region(r)!=before)return 0;
 volatile unsigned char *bytes=(volatile unsigned char*)r;
 for(unsigned k=0;k<sizeof *r;k++)bytes[k]=0;
 r->state.head_guard=0x4321a5b6u;r->end_a=GUARD_A;r->end_b=GUARD_B;
 return 1;
}
static State *checked_region(Region *r,const volatile uint32_t *h){
 if(!r||!heap_bounds(h)||r->state.head_guard!=0x4321a5b6u||r->end_a!=GUARD_A||r->end_b!=GUARD_B)return 0;
 return &r->state;
}
enum { START_UNKNOWN,START_METADATA,START_SP,START_CHANGED,START_GUARD,START_LATCH,START_OK };
unsigned region_reason(uint32_t latch,int valid){
 if(latch==REGION_ADDR)return valid?START_OK:START_GUARD;
 return latch<=START_CHANGED?latch:START_LATCH;
}
#ifdef TARGET_4486
_Static_assert(sizeof(Region)==REGION_END-REGION_ADDR,"capture region changed");
#define HEAP4486 ((const volatile uint32_t*)0x20002b40u)
/* Combined layout extends stock zero fill by one word, ending at heap start. */
#define BOOT_LATCH ((volatile uint32_t*)0x20006a54u)
static State *bound_state(void){
 if(state_binding!=REGION_ADDR||*BOOT_LATCH!=REGION_ADDR)return 0;
 return checked_region((Region*)REGION_ADDR,HEAP4486);
}
/* Stock startup calls the constructor iterator with [first,last).
   Preserve its arguments. RAM decompression has already completed. */
void boot4486(uintptr_t first,uintptr_t last){
 Region *r=(Region*)REGION_ADDR;
 uintptr_t sp;
 __asm__ volatile("mrs %0, msp":"=r"(sp));
 int initial_sp_ok=sp>=REGION_END+4096u&&sp<=0x20050000u;
 int observe=state_binding==REGION_ADDR&&*BOOT_LATCH==0&&can_observe(HEAP4486,sp);
 uint32_t before=observe?fingerprint_region(r):0;
 ((void(*)(uintptr_t,uintptr_t))0x0805b979u)(first,last);
 __asm__ volatile("mrs %0, msp":"=r"(sp));
 if(state_binding!=REGION_ADDR||*BOOT_LATCH!=0)return;
 if(!initial_sp_ok)*BOOT_LATCH=START_SP;
 else if(!observe||!heap_bounds(HEAP4486))*BOOT_LATCH=START_METADATA;
 else if(sp<REGION_END+4096u||sp>0x20050000u)*BOOT_LATCH=START_SP;
 else if(!finish_region(r,HEAP4486,sp,before))*BOOT_LATCH=START_CHANGED;
 else{
   __asm__ volatile("dmb sy":::"memory");
   *BOOT_LATCH=REGION_ADDR;
 }
}
#endif
