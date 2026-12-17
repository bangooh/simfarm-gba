#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

// Isolate the map pixels from the static window art left out by HOSTCHECK.
#include <string.h>
static const u8 frames74[BG74_MINIMAP-69][34560] __attribute__((aligned(4)));
#include "atlas.h"
static void dot79(int x,int y,int ink){
 packedBank[(30*(y>>3)+(x>>3))*64+(y&7)*8+(x&7)]=ink;
}
static int label79(int x,int y,const char*text0,int ink){
 (void)y;(void)text0;(void)ink;return x;
}
static void atlasPixels102(void){
 u8 before[ATLAS_BG97];
 for(int i=0;i<8;i++)for(int dry=0;dry<2;dry++){
  init();N=i;homeField();HAZ[2]=dry;mode=ATLAS;mapHelp72=atlasFocus98=0;
  for(int layer=0;layer<9;layer++){
   layer72=layer;render();liveAtlas(0);
   for(int y=0;y<128;y++)for(int x=0;x<128;x++){
    int ink=packedBank[atlasPixel97(x,y)];assert(ink>=1&&ink<=15);
   }
   if(!i&&!dry){
    if(layer==1){
     assert(packedBank[atlasPixel97(0,0)]==atlasEGA102[1]);
     assert(packedBank[atlasPixel97(2,35)]==atlasEGA102[5]);
     assert(packedBank[atlasPixel97(45,35)]==atlasEGA102[4]);
    }
    if(layer==3){
     assert(packedBank[atlasPixel97(6,48)]==ink77[6]);
     assert(packedBank[atlasPixel97(90,35)]==ink77[6]);
     assert(packedBank[atlasPixel97(47,28)]==atlasEGA102[9]); // no frame over the HUD margins
     assert(packedBank[atlasPixel97(48,29)]==atlasEGA102[9]);
    }
   }
   memcpy(before,packedBank,sizeof before);
   for(int b=0;b<4;b++){
    atlasFocus98=1;mx72=(b&1)?95:0;my72=(b&2)?95:0;
    liveAtlas(1);mapHelp72=1;liveAtlas(1);mapHelp72=atlasFocus98=0;liveAtlas(1);
    assert(!memcmp(before,packedBank,sizeof before));
   }
  }
 }
}
static void checkAtlas98(int focus,int layer,int x,int y){
 assert(mode==ATLAS&&!mapHelp72);
 assert(atlasFocus98==focus&&layer72==layer);
 assert(mx72==x&&my72==y);
 assert(nr78==(focus||layer!=0));
 if(focus){
  assert(rings78[0].x==47&&rings78[0].y==15&&rings78[0].w==130&&rings78[0].h==130);
 }else if(nr78){assert(rings78[0].x==8+19*((layer-1)%2));assert(rings78[0].y==13+19*((layer-1)/2));}
}
static void legend98(void){
 int f=atlasFocus98,l=layer72,x=mx72,y=my72;
 action(4);assert(mode==ATLAS&&mapHelp72);
 assert(!examineKeys96(4,1)&&mapHelp72);assert(!examineKeys96(0,0));checkAtlas98(f,l,x,y);
 action(4);assert(!examineKeys96(2,2));checkAtlas98(f,l,x,y);
}
static void fromMenu98(void){
 assert(mode==MAP);
 action(8);assert(mode==PAUSE&&!tab&&!drop);
 action(16);action(16);action(16);
 assert(win==3);
 action(1);checkAtlas98(0,0,tx,ty);
 assert(!editClosed102);
}
static void startup98(void){
 Setup93 s;initialRegion93(&s);selectCell93(&s,0,8);
 startFarm93(&s,0);
 int x=tx,y=ty;
 assert(mode==MAP&&ui&&!sheet&&!editClosed102&&running==2);
 fromMenu98();checkAtlas98(0,0,x,y);
 legend98();
 action(128);checkAtlas98(0,1,x,y);
 action(128);checkAtlas98(0,3,x,y);
 action(16);checkAtlas98(0,4,x,y);
 action(32);action(64);action(64);checkAtlas98(0,0,x,y);
 action(1);checkAtlas98(1,0,x,y);
 action(16);checkAtlas98(1,0,x+1,y);
 legend98();
 action(2);checkAtlas98(0,0,x,y);
 action(2);assert(mode==PAUSE);action(2);assert(mode==MAP&&tx==x&&ty==y&&running==2);
}
static void layers98(void){
 int x=tx,y=ty;
 fromMenu98();
 action(512);checkAtlas98(0,8,x,y);
 action(256);checkAtlas98(0,0,x,y);
 for(int l=0;l<9;l++){
  int step=l==1?8:1;
  checkAtlas98(0,l,x,y);
  action(1);checkAtlas98(1,l,x,y);
  action(16);checkAtlas98(1,l,x+step,y);
  action(128);checkAtlas98(1,l,x+step,y+step);
  action(32);action(64);checkAtlas98(1,l,x,y);
  action(2);checkAtlas98(0,l,x,y);
  action(256);
 }
 checkAtlas98(0,0,x,y);
 action(2);assert(mode==PAUSE&&tx==x&&ty==y);
 action(1);checkAtlas98(0,0,x,y);
 action(1);action(32);action(128);action(1);
 assert(mode==MAP&&tx==x-1&&ty==y+1);
}
static void property98(void){
 int x=tx,y=ty;u32 cash=F.cash;
 fromMenu98();
 action(16);checkAtlas98(0,1,x,y);
 action(1);checkAtlas98(1,1,x,y);assert(F.cash==cash);
 action(16);checkAtlas98(1,1,x+8,y);
 while(mx72>7)action(32);
 while(my72>7)action(64);
 int px=mx72,py=my72;
 int price=quoteLand(0,occupiedParcels());
 assert(!owner(0)&&cash>=price);action(1);checkAtlas98(1,1,px,py);
 assert(owner(0)==1&&F.cash==cash-price&&tx==x&&ty==y);
 int sale=quoteLand(0,occupiedParcels());action(1);checkAtlas98(1,1,px,py);
 assert(!owner(0)&&F.cash==cash-price+sale&&tx==x&&ty==y);
 u32 balance=F.cash;F.cash=price-1;action(1);assert(!owner(0)&&F.cash==price-1);F.cash=balance;
 mx72=HOMESITE/12*8;my72=HOMESITE%12*8;action(1);assert(event72==13&&mode==ATLAS);action(1);
 mx72=FIELD54(0)[0];my72=FIELD54(0)[1];action(1);assert(event72==14&&mode==ATLAS);action(1);
 assert(F.cash==balance);action(2);action(2);assert(mode==PAUSE);action(2);assert(mode==MAP);
}
static void corners98(void){
 for(int i=0;i<4;i++){
  int x=i&1?95:0,y=i&2?95:0;
  seek(x,y);fromMenu98();action(1);
  action(x?16:32);action(y?128:64);checkAtlas98(1,0,x,y);
  action(1);assert(mode==MAP&&tx==x&&ty==y);
 }
}
// Compute visible terrain bounds directly from screen pixels rather than
// calling the production border helper. Require one border and no cross.
static void frame104(int vx,int vy,int inset,int top){
 int n=0;
 for(int y=0;y<128;y++)for(int x=0;x<128;x++){
  int u=x*3/4,v=y*3/4;
  if(u<vx+inset||u>=vx+30||v<vy+top||v>=vy+top+17)continue;
  if((x-1)*3/4>=vx+inset&&(x+1)*3/4<vx+30&&
     (y-1)*3/4>=vy+top&&(y+1)*3/4<vy+top+17&&x!=0&&y!=0)continue;
  int index=atlasPixel97(x,y),found=0;
  for(int j=0;j<atlasMarks97;j++){
   u32 a=((Word91*)(packedBank+ATLAS_UNDER97))[j];
   if((a&65535)==(unsigned)index){
    assert(packedBank[index]!=(a>>16));found++;
   }
  }
  assert(found==1);n++;
 }
 assert(atlasMarks97==n);
}
static void navigation104(void){
 int count=0;
 for(int layer=0;layer<9;layer++)if(layer!=1){
  init();fromMenu98();for(int j=0;j<layer;j++)action(256);
  int x=X,y=Y,u=tx,v=ty;
  liveAtlas(0);frame104(x,y,4,1);
  action(1);action(16);action(128);liveAtlas(1);
  assert(X==x&&Y==y&&tx==u&&ty==v);frame104(x+1,y+1,4,1);
  unsigned char saved[BANK_BYTES];memcpy(saved,packedBank,sizeof saved);
  for(int j=0;j<50;j++)streetStep();
  assert(routesDirty==ATLAS_TAG97&&!memcmp(saved,packedBank,sizeof saved));
  legend98();action(2);liveAtlas(1);assert(!atlasFocus98);frame104(x,y,4,1);
  action(1);
  static const int keys[]={32|64,16,128,32,64};
  for(int b=0;b<5;b++){
   for(int j=0;j<100;j++)action(keys[b]);
   int vx=(b==1||b==2)?66:0,vy=(b==2||b==3)?76:0;
   liveAtlas(1);frame104(vx,vy,4,1);
   assert(X==x&&Y==y&&tx==u&&ty==v);count++;
  }
  action(16|128);liveAtlas(1);frame104(1,1,4,1);
  action(1);assert(mode==MAP&&X==1&&Y==1&&tx==u-x+1&&ty==v-y+1);
  fromMenu98();liveAtlas(0);frame104(1,1,4,1);
  action(1);action(1);assert(mode==MAP&&X==1&&Y==1);
 }
 init();seek(0,0);fromMenu98();liveAtlas(0);frame104(0,0,0,0);
 action(1);action(16);liveAtlas(1);frame104(1,0,0,0);
 action(1);assert(mode==MAP&&X==1&&tx==1&&Y==0&&ty==0);
 init();seek(95,95);fromMenu98();liveAtlas(0);frame104(66,76,4,3);
 printf("0.9.0: EDIT startup, measured 26x17 or 30x17 frame, %d edge stops, single-tile preview, B rollback, A commit, reopen and traffic cache OK\n",count);
}
int main(void){
 init();startup98();layers98();property98();corners98();atlasPixels102();navigation104();
 puts("ATLAS: startup and menu, two-stage selection, nine layers, legend, GOTO, in-map BUY, SELL, funds and rejected plots and 576 corner and legend restores OK");
 return 0;
}
