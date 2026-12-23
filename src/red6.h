// FLASH1M transport for EZODE-B. DRED06 command sequence and IWRAM reader adapted
// to SimFarm's startup, audio IRQ chain and free-running frame clock.
static u32 redError;
enum { RED_SECTOR=4096 };
#ifdef HOSTCHECK
static void redCopy(const volatile u8 *p,u8 *dst,u32 size){
    while(size--)*dst++=*p++;
}
static int redCompare(const volatile u8 *p,const u8 *buf,u32 size){
    while(size--)if(*p++!=*buf++)return 1;
    return 0;
}
static u32 redHash(const volatile u8 *p,u32 n){return streamHash(p,n);}
static volatile u8 *redRead(u32 b){return flash84+b*65536;}
static int redSector(u32 s,const u8 *buf){
    u8 *dst=flash84+s*RED_SECTOR;
    for(int i=0;i<RED_SECTOR;i++)dst[i]=255;
    for(int i=0;i<RED_SECTOR;i++){
        if(fail84&&RED_SECTOR-i<=fail84)return 0;
        dst[i]=buf[i];
    }
    return 1;
}
#else
typedef struct {u32 vector;u16 ie,ime,ctl,reload,wait;} RedRegs;
extern u8 redKernel[],__red_image[];
#define RED_VECTOR (*(volatile u32*)0x03007ffc)
#define RED_TICKS (*(volatile u32*)(redKernel+184))
#define RED_CHAIN (*(volatile u32*)(redKernel+188))
#define redByte ((u8(*)(const volatile u8*))(redKernel+1))
#define redCopy ((void(*)(const volatile u8*,u8*,u32))(redKernel+5))
#define redCompare ((u32(*)(const volatile u8*,const u8*,u32))(redKernel+25))
static u32 redHash(const volatile u8 *p,u32 n){
    return ((u32(*)(const volatile u8*,u32,u32))(redKernel+57))(p,n,2166136261u);
}
static inline void redUnlock(void){ FLASH[0x5555]=0xaa;FLASH[0x2aaa]=0x55; }
static __attribute__((noinline)) void redIssue(u8 c){ redUnlock(); FLASH[0x5555]=c; }
static void redBank(u32 b){redIssue(0xb0);FLASH[0]=b;}
static __attribute__((noinline)) void redDelay(void){for(volatile u16 i=20000;i;--i){}}
static inline void redRefresh(void){
    // Refresh the reader after the erase command and before the byte loop.
    *(volatile u32*)redKernel=*(const volatile u32*)__red_image;
}
static int redStart(RedRegs *s){
    u32 state=((u32(*)(void))(redKernel+160))();
    // TM2 is already counting for the game. It must not own an IRQ.
    if((state&128)||(R(0x10a)&64)||(R(0x200)&32)||(R(0x202)&32)){ redError=902;return 0; }
    s->wait=R(0x204); R(0x204)=s->wait|3;
    redRefresh();
    redIssue(0x90);redDelay();
    u32 id=(u32)redByte(FLASH+1)<<8;id|=redByte(FLASH);
    redIssue(0xf0);FLASH[0x5555]=0xf0;redDelay();
    if(id!=0x1362&&id!=0x09c2){redError=100000+id;R(0x204)=s->wait;return 0;}
    s->ime=R(0x208);R(0x208)=0;
    s->ie=R(0x200);s->ctl=R(0x10a);s->reload=R(0x108);R(0x10a)=0;s->vector=RED_VECTOR;
    RED_CHAIN=s->vector;RED_VECTOR=(u32)redKernel+92;
    R(0x208)=s->ime;
    return 1;
}
static void redEnd(RedRegs *s){
    R(0x208)=0;
    R(0x10a)=0;R(0x108)=s->reload;R(0x10a)=s->ctl;
    // The title and play clocks both wrap to zero. Once started, writing
    // zero changes the next reload, leaving the restored count running.
    if(s->ctl&128)R(0x108)=0;
    R(0x202)=32;
    R(0x200)=s->ie;RED_VECTOR=s->vector;R(0x204)=s->wait;R(0x208)=s->ime;
}
// Always perform a final read on DQ5 or timeout. Return the last sample separately.
static __attribute__((noinline)) u32 redWait(volatile u8 *p,u8 want,u32 limit,u8 *last){
    u16 saved=R(0x208);R(0x208)=0;R(0x10a)=0;R(0x200)|=32;
    RED_TICKS=limit;R(0x108)=65469;R(0x10a)=0xc2;R(0x202)=32;R(0x208)=1;
    u32 guard=limit*4096;u32 err=0;
    u8 seen;
    while((seen=redByte(p))!=want){
        if((seen&32)||!RED_TICKS||!--guard){
            u32 why=(seen&32)?1:2;
            seen=redByte(p);
            if(seen!=want){FLASH[0x5555]=0xf0;err=why;}
            break;
        }
    }
    R(0x208)=0;R(0x108)=0;R(0x10a)=0;R(0x200)&=~32;R(0x202)=32;R(0x208)=saved;
    // If the byte status failed, F0 has already returned to array mode.
    // Confirm twice from the same address before deciding to erase again.
    if(err && limit==10){
        redDelay();
        if(redByte(p)==want && redByte(p)==want)err=0;
    }
    *last=seen;
    return err;
}
// Keep the same page-level recovery and exact mismatch address.
static __attribute__((noinline)) int redRecheck(u32 s,const u8 *buf,u32 first){
    volatile u8 *dest=FLASH+((s&15)<<12);
    // Never treat the original mismatch as success. Require two complete
    // matching passes at one recovery stage, with no writes between.
    for(u32 n=0;n<4;n++){
        if(n==1)redDelay();
        // One last return to array reads if the first three checks failed.
        if(n==3){redIssue(0xf0);redDelay();}
        if(n>=2){redBank(s>>4); (void)redByte(dest);}
        u32 m=redCompare(dest,buf,4096);
        if(!m&&!redCompare(dest,buf,4096))return 1;
    }
    redError=1400000000u+s*10000000+(4096-(first>>8))*1000+(first&255);
    return 0;
}
static __attribute__((noinline)) int redProgram(u32 s,const u8 *buf){
    u8 value;
    u32 bank=s>>4;
    volatile u8 *dest=FLASH+((s&15)<<12);
    redBank(bank);
    for(u32 inner=0;;inner++){
        redIssue(0x80);redUnlock();dest[0]=0x30;
        redRefresh();
        u32 e=redWait(dest,255,2000,&value);
        if(!e)break;
        if(inner){redError=2000000+e*100000+s*1000+value;return 0;}
    }
    redBank(bank);
    redRefresh();
    for(u32 i=0;i<4096;i++){
        redIssue(0xa0);dest[i]=buf[i];
        if(redWait(dest+i,buf[i],10,&value)){
            redError=1000000000u+s*10000000+i*1000+value;return 0;
        }
    }
    redBank(bank);
    u32 mismatch=redCompare(dest,buf,4096);
    if(!mismatch)return 1;
    return redRecheck(s,buf,mismatch);
}
static int redSector(u32 s,const u8 *buf){
    for(u32 i=0;i<4;i++)if(redProgram(s,buf)){redError=0;return 1;}
    return 0;
}

static volatile u8 *redRead(u32 b){
    redBank(b);
    (void)redByte(FLASH);
    return FLASH;
}
#endif
