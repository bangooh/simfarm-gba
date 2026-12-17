// Standalone mGBA diagnostic. Use in a fresh work directory with the
// generated audio files, mixer103.h, start.s, link.ld and fix.py.
typedef unsigned short u16;
typedef unsigned char u8;
typedef unsigned u32;
#define R(n) (*(volatile u16*)(0x04000000+(n)))
#define W(n) (*(volatile u32*)(0x04000000+(n)))
static struct{volatile unsigned options;} extra;
#define EXTRA extra
volatile int song,sound,running,mode;
#include "audio.h"
#include "mixer103.h"
__attribute__((used,retain,section(".savecode")))const int lab103=103;
static void nextFrame(void){while(R(6)>=160){}while(R(6)<160){}}
void game(void){
 R(0)=128;R(0x204)|=3;R(0x84)=128;mixerInit103();song=0;bgm();
 for(int k=1;k<=25;k++){
  for(int j=0;j<16;j++)nextFrame();
  mode=k;sound=k;play();
  while(fxLeft103)nextFrame();
  mode=0;
 }
 silence103();running=1;for(;;)nextFrame();
}
