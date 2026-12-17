// Exercise the real IRQ path under sampled register states. No emulator
// internals are needed for this deadline and channel-isolation regression.
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "audio.h"
typedef unsigned char u8;
typedef uint16_t u16;
typedef uintptr_t u32;
static unsigned reg[0x210];
static uintptr_t wide[0x210];
#define R(n) reg[n]
#define W(n) wide[n]
static struct{int options;}extra;
#define EXTRA extra
static int song,sound;
const u8 audioBank[8*1024*1024]={0};
void audioIRQ103(void){}
#include "mixer103.h"
static void tick(void){R(0x10c)=65536-QUANTUM103;audioTick103();}
int main(void){
 // An opening press, even if held across multiple IRQs, is never a new edge.
 watchAtlas105=1;atlasHeld105=1;R(0x130)=1022;tick();tick();assert(!atlasEdge105);
 R(0x130)=1023;tick();R(0x130)=1022;tick();R(0x130)=1023;tick();assert(atlasEdge105==1);
 atlasEdge105=0;R(0x130)=1021;tick();assert(atlasEdge105==2);
 watchAtlas105=atlasEdge105=0;R(0x130)=1022;tick();assert(!atlasEdge105);
 unsigned count=0;
 for(int k=1;k<=8;k++)for(int i=1;i<=25;i++)for(int phase=0;phase<128;phase++){
  silence103();R(0x10c)=65536-128+phase;
  song=k;bgm();sound=i;play();unsigned old=remaining;
  assert(songNow==k&&W(0xc8)==(uintptr_t)(audioBank+songOffset[k-1]));
  assert(W(0xbc)==(uintptr_t)(audioBank+fxOffset[i-1]));
  assert(R(0xc6)&&R(0xd2)&&R(0x100)==65536-fxPeriod[i-1]);
  unsigned e=0;
  while(R(0xc6)){tick();e+=128;assert(e<65536);}
  assert(e-phase>=fxTicks[i-1]&&e-phase<fxTicks[i-1]+128);
  assert(remaining==old-e&&R(0xd2)&&!(R(0x82)&0x300));
  while(remaining>128){tick();e+=128;}
  tick();e+=128;
  assert(e-phase>=songTicks[k-1]&&e-phase<songTicks[k-1]+128);
  assert(remaining==songTicks[k-1]&&songNow==k);count++;
 }
 silence103();song=1;bgm();song=2;bgm();assert(songNow==1);
 while(songNow==1)tick();
 assert(songNow==2);sound=1;play();song=0;bgm();
 assert(!R(0xd2)&&R(0xc6));song=2;bgm();extra.options=16;bgm();
 assert(!R(0xc6)&&R(0xd2));play();assert(!R(0xc6));
 silence103();for(int j=0;j<10000;j++)tick();
 assert(!R(0xd2)&&!R(0xc6)&&!remaining&&!fxLeft103);
 printf("PASS %u mixer cases, 8 songs, 25 effects and 128 timer phases, separate mute, title hand-off and stop.\n",count);return 0;
}
