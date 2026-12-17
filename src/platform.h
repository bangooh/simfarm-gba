#include "codec.h"
static void invalidateNav(void);
#ifdef HOSTCHECK
static Save cache;
static u8 flash84[131072];
static int fail84;
#else
#define R(a) (*(volatile u16*)(0x4000000+(a)))
#define W(a) (*(volatile u32*)(0x4000000+(a)))
#define FLASH ((volatile u8*)0xe000000)
__attribute__((used)) const char saveID[]="FLASH1M_V103";
static void cmd(int op){FLASH[0x5555]=0xaa;FLASH[0x2aaa]=0x55;FLASH[0x5555]=op;}
static void bank(int b){cmd(0xb0);FLASH[0]=b;}
static int poll(int i,u8 v){
 for(int n=0;n<2000000;n++)if(FLASH[i]==v&&FLASH[i]==v)return 1;
 FLASH[0]=0xf0;return 0;
}
_Static_assert(sizeof(Save)==159940,"SFMK layout changed");
#endif
static int appendName84(int,int);
#include "slots84.h"
#include "names90.h"
