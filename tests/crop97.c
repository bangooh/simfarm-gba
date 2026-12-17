// Compile from the source folder with clang -I. -O1 -fsanitize=undefined qa/crop97.c
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void focus97(int right){
 assert(mode==MARKET&&sheet==BG74_SWAP&&marketPage==2&&fileCrop90);
 assert(!liveClock93()&&nr78==1&&confirmCrop90==right);
 if(right){
  int n=candidate<8?candidate:7;
  assert(rings78[0].x==122&&rings78[0].y==(6+n)*8-1);
 }else{
  assert(rings78[0].x==(3+3*(row%4))*8&&rings78[0].y==(6+2*(row/4))*8);
 }
}
static void move97(int index){
 for(int i=0;i<4&&row%4!=index%4;i++)action(16);
 for(int i=0;i<4&&row/4!=index/4;i++)action(128);
 assert(row==index);focus97(0);
}
int main(void){
 int tests=0,locked=0;
 for(int farm=0;farm<8;farm++){
  init();N=farm;homeField();desktop();action(128);action(1);
  for(int k=0;k<CROP93;k++)action(128);
  action(1);focus97(0);
  int initial=row,first=candidate,spares[8],n=0;
  for(int c=0;c<24;c++)if(!listed(c)){assert(n<8);spares[n++]=c;}
  assert(n==8&&first==0&&initial==0);while(initial<16&&slotLock(initial))initial++;assert(initial<16);
  u8 keep[16];memcpy(keep,LOCAL.active,16);
  printf("SCEN%d first slot %d file %s, locked",farm,initial+1,cropFiles90[first]);
  for(int i=0;i<16;i++){
   move97(i);
   action(32);assert(row==(i/4)*4+((i+3)%4));action(16);assert(row==i);
   action(64);assert(row==(i+12)%16);action(128);assert(row==i);
   assert(candidate==first);
   action(1);
   if(slotLock(i)){
    focus97(0);assert(sound==FX_UHOH);locked++;printf(" %d",i+1);
   }else{
    focus97(1);action(16);action(32);assert(row==i&&candidate==first);
    for(int k=0;k<24;k++){assert(candidate==k);focus97(1);action(128);assert(row==i);}
    assert(candidate==first);action(64);assert(candidate==23);action(128);
    action(2);focus97(0);assert(row==i);
   }
   assert(!memcmp(LOCAL.active,keep,16));
  }
  puts("");
  action(2);assert(mode==PAUSE&&!marketPage&&!fileCrop90&&!confirmCrop90);
  if(slotLock(initial))continue;
  action(1);focus97(0);move97(initial);
  action(1);focus97(1);F.bought[25+row]++;
  assert(slotLock(row));action(1);focus97(0);assert(!memcmp(LOCAL.active,keep,16));
  F.bought[25+row]--;action(1);focus97(1);
  while(candidate!=keep[initial])action(128);
  action(1);focus97(0);assert(!memcmp(LOCAL.active,keep,16));
  action(1);focus97(1);while(candidate!=spares[1])action(128);
  int c=spares[1];assert(candidate==c);assert(!memcmp(LOCAL.active,keep,16));
  action(1);assert(mode==PAUSE&&!fileCrop90&&!confirmCrop90&&!marketPage&&sound==FX_COMPBEEP);
  assert(!listed(keep[initial]));keep[initial]=c;assert(!memcmp(LOCAL.active,keep,16));
  assert(L.market[initial]==biology[c][0]&&LOCAL.history[initial][29]==biology[c][0]);
  assert(L.seed[initial]==cropSeed90[c]);tests++;
 }
 assert(tests&&locked);
 printf("LOAD CROP: 128 slots, %d locks, %d swaps, A to select then apply, B to back out, price and seed OK\n",locked,tests);
 return 0;
}
