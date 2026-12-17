#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void marketScreen98(int i){
 assert(mode==MARKET&&sheet==BG74_HISTORY&&row==i&&!fileCrop90&&!confirmCrop90);
 assert(nr78==1&&rings78[0].x==136+24*(i%4)&&rings78[0].y==16+24*(i/4)&&rings78[0].w==24&&rings78[0].h==24);
}
int main(void){
 static const int prices[]={12987,7904,3032,3040,2970,5784,1925,3822,2586,4213,8384,5665,3990,13296,9135,4648};
 init();
 for(N=0;N<8;N++)for(int i=0;i<16;i++){
  assert(L.market[i]==biology[G(i)][0]&&L.seed[i]==cropSeed90[G(i)]);
  for(int j=0;j<29;j++)assert(!LOCAL.history[i][j]);
  assert(LOCAL.history[i][29]==L.market[i]);
  if(N==2&&G(i)==4)assert(marketPrice98(i)==4335);
 }
 N=0;action(8);action(32);action(1);
 for(int i=0;i<16;i++){
  marketScreen98(i);assert(marketPrice98(i)==prices[i]);assert(!contracts(i));
  action(4);marketScreen98(i);action(1);marketScreen98(i);
  action(16);if(i%4==3)action(128);
 }
 marketScreen98(0);action(2);assert(mode==PAUSE);
 action(32);action(1);assert(mode==MAP&&ui);
 // Compare 480 bar positions to captures from one DOS Design Terrain run.
 init();JOBS.seed0=6524;assert(fresh54());
 u32 h=2166136261u;
 for(int i=0;i<16;i++){
  int base=biology[G(i)][0];assert(L.market[i]==base&&L.seed[i]==cropSeed90[G(i)]);
  for(int t=0;t<30;t++){
   int y=marketTop98(LOCAL.history[i][t],base);assert(y>=0&&y<105);
   int cell=marketCell101(LOCAL.history[i][t],base);
   assert(cell>=1&&cell<=103&&cell%3==1&&abs(cell-y)<=1);
   h=(h^y)*16777619u;
  }
 }
 printf("GBA bar position hash %08x\n",h);fflush(stdout);
 assert(h==0xec3d75aeu);
 puts("MARKET VALUE: single window, 16 DOS prices, 8 preset starts, 480 designed chart positions OK");
 return 0;
}
