// The sound FIFOs keep reading during a long redraw, including when the
// main loop misses VBlanks. TM3 counts in 1/16384 s units regardless of
// game speed, and its interrupt owns both playback deadlines. TM0 drives
// FIFO A (effects), TM1 drives FIFO B (music), TM2 remains the game clock.
extern const u8 audioBank[];
extern void audioIRQ103(void);
enum { QUANTUM103=128, TIMER3_IRQ103=1<<6 };
static volatile unsigned songNow,remaining,fxLeft103,nextSong103;
static unsigned deadline103(unsigned len){
 // Include the fraction of the current IRQ period already elapsed.
 return len+(R(0x10c)&(QUANTUM103-1));
}
static void muteFx103(void){
 R(0x102)=0;R(0xc6)=0;fxLeft103=0;
 R(0x82)=(R(0x82)&0x7000)|0x0804;
}
static void music103(unsigned id){
 R(0x106)=0;R(0xd2)=0;songNow=id;
 unsigned other=R(0x82)&0x0300;
 if(!id){remaining=0;R(0x82)=other|0x8004;return;}
 R(0x82)=other|0xf004;
 W(0xc8)=(u32)(audioBank+songOffset[id-1]);W(0xcc)=0x40000a4;R(0xd2)=0xb640;
 R(0x104)=65536-songPeriod[id-1];R(0x106)=128;
 remaining=deadline103(songTicks[id-1]);
}
// A day change can occupy several refreshes. Retain a short START tap
// across the map update only. Held controls and A-to-examine stay live.
static volatile u16 watchStart103,startEdge103;
// Capture a single fresh A/B press while the atlas is being painted. The
// button that opened the window must first be released before it can count.
static volatile u16 watchAtlas105,atlasHeld105,atlasEdge105;
void audioTick103(void){
 R(0x202)=TIMER3_IRQ103;
 if(watchStart103&&!(R(0x130)&8))startEdge103=8;
 if(watchAtlas105){
  unsigned k=~R(0x130)&3,edge=k&~atlasHeld105;
  if(edge&&!atlasEdge105)atlasEdge105=edge;
  atlasHeld105=k;
 }
 if(fxLeft103){
  if(fxLeft103<=QUANTUM103)muteFx103();
  else fxLeft103-=QUANTUM103;
 }
 if(remaining){
  if(remaining<=QUANTUM103)music103(nextSong103);
  else remaining-=QUANTUM103;
 }
}
static void mixerInit103(void){
 R(0x208)=0;R(0x10e)=0;
 *(volatile u32*)0x03007ffc=(u32)audioIRQ103;
 R(0x202)=TIMER3_IRQ103;R(0x200)=TIMER3_IRQ103;
 R(0x10c)=65536-QUANTUM103;R(0x10e)=0xc3;
 R(0x208)=1;
}
static void silence103(void){
 R(0x208)=0;muteFx103();nextSong103=0;music103(0);R(0x208)=1;
}
static void bgm(void){
 unsigned id=(unsigned)song<=sizeof(songTicks)/sizeof(*songTicks)?(unsigned)song:0;
 if((EXTRA.options&16)&&fxLeft103){R(0x208)=0;muteFx103();R(0x208)=1;}
 if(id==nextSong103)return;
 R(0x208)=0;nextSong103=id;
 // The opening theme continues into the farm. Let it reach its
 // measured end before switching to the farm track. Mute immediately.
 if(!id||songNow!=SONG_AMAIN)music103(id);
 R(0x208)=1;
}
static void play(void){
 unsigned i=(unsigned)sound-1;
 R(0x208)=0;muteFx103();
 if(!(EXTRA.options&16)&&i<sizeof(fxTicks)/sizeof(*fxTicks)){
  R(0x82)=(R(0x82)&0x7000)|0x0b04;
  W(0xbc)=(u32)(audioBank+fxOffset[i]);W(0xc0)=0x40000a0;R(0xc6)=0xb640;
  R(0x100)=65536-fxPeriod[i];R(0x102)=128;
  fxLeft103=deadline103(fxTicks[i]);
 }
 R(0x208)=1;
}
