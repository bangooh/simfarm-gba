// Host-only. Build from the game root with cc -I. qa/sfx103actions.c.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
static int checked,failed;
static void fx103(int k,int expected,int line){
 action(k);checked++;
 if(sound!=expected){
  fprintf(stderr,"line %d: mode=%d key=%d expected=%d actual=%d\n",line,mode,k,expected,sound);
  failed++;
 }
}
#define expect(k,fx) fx103((k),(fx),__LINE__)
static void desktop103(int icon){
 init();action(8);assert(mode==PAUSE);
 win=icon;expect(1,FX_CLICK);
}
static void windows103(void){
 for(int i=0;i<9;i++){
  desktop103(i);expect(2,FX_CLICK);
 }
 for(int i=0;i<10;i++){
  init();action(8);tab=4;drop=1;pauseRow=i;
  expect(1,i==6?FX_COMPBEEP:i==3||i==9?FX_CLICK:0);
 }
 desktop103(6);expect(1,0);expect(1,FX_COMPBEEP);
 bankDigit72=BANK_CLOSE;expect(1,FX_COMPBEEP);
 desktop103(8);expect(16,FX_CLICK);expect(128,FX_CLICK);
 desktop103(3);expect(128,FX_CLICK);expect(128,FX_CLICK);
 action(1);assert(atlasFocus98&&layer72!=1);expect(1,0);
 desktop103(1);expect(128,FX_CLICK);action(1);
 assert(assetList&&saleFocus97);expect(128,FX_CLICK);
 u32 money0=F.cash;expect(1,FX_CLICK);assert(F.cash>money0);
 action(32);expect(128,FX_CLICK);action(1);
 assert(sellHerd&&saleFocus97);money0=F.cash;expect(1,FX_CLICK);assert(F.cash>money0);
}
static void placement103(void){
 desktop103(0);expect(64,FX_CLICK);expect(64,FX_CLICK);
 assert(buyTab==BUY_MACHINERY);
 expect(16,FX_CLICK);expect(32,FX_CLICK);expect(1,FX_CLICK);
 assert(delivery==BUY_STORE101&&buyIndex()==0);
 seek(62,38);expect(1,FX_PLOPITEM);expect(1,FX_UHOH);
 seek(83,37);assert(owner(parcelIndex(tx,ty))!=1);expect(1,0);
 seek(62,25);expect(1,FX_PLOPITEM);
 for(int sp=0;sp<4;sp++){
  init();delivery=sp+1;seek(66,29);
  int n=H.size;expect(1,FX_PLOPITEM);assert(H.size==n+1);
  delivery=sp+1;expect(1,FX_UHOH);
  assert(H.size==n+1);
  sound=0;AN(n).flags|=8;stepAnimal(&AN(n),0,0);
  assert(sound==voices[sp]||(sp==1&&sound==FX_COW2)||(sp==3&&sound==FX_SHEEP2));
 }
 for(int t=1;t<=5;t++){
  init();tool=t;seek(66,29);expect(1,0);
  expect(1,t==5?FX_PLOPITEM:FX_PLOPTOOL);
  assert(!drag&&alert==15);
  if(t!=5){action(1);expect(1,FX_UHOH);}
 }
 init();delivery=7;seek(66,29);expect(1,0);
}
static void weekly103(void){
 init();H.size=1;L.day=6;
 for(int sp=0;sp<4;sp++){
  AN(0)=(Animal){.x=66,.y=29,.sp=sp,.health=220};
  for(int bit=0;bit<2;bit++){
   H.turn=2*75;H.random=bit<<8;sound=0;herdDay();
   assert(sound==voices[sp]+((sp==1||sp==3)?bit:0));
   H.turn=2*74;sound=0;herdDay();assert(!sound);
  }
 }
}
int main(void){
 windows103();placement103();weekly103();
 printf("DOS sound events: %d key checks, %d mismatches; four species, both cow/sheep variants and weekly trigger OK\n",checked,failed);
 return !!failed;
}
