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
_Static_assert(sizeof(Save)==159940,"SFMK layout changed");
#endif
#include "red6.h"
static int appendName84(int,int);
#include "slots84.h"
#include "names90.h"
