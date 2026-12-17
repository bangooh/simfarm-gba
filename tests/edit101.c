// clang -I. -O1 -fsanitize=undefined qa/edit101.c -o /tmp/edit101 && /tmp/edit101
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

static void focus101(int x,int y){
 center(x,y);seek(x,y);render();
 assert(mode==MAP&&!sheet&&tx==x&&ty==y);
}
static void examine101(int id,int pic){
 int x=tx,y=ty;
 action(1);
 assert(mode==EXAM72&&sheet==BG74_ILLUS&&inspectId72==id);
 assert(pic72==pic&&portrait==pic);
 for(int i=0;i<60;i++)
  assert(view[(2+i/12)*32+9+i%12]==EXAM_PHOTO96+i);
 assert(!examineKeys96(17,16)&&mode==EXAM72&&tx==x&&ty==y);
 assert(!examineKeys96(0,0)&&mode==MAP&&!sheet&&tx==x&&ty==y);
}
static void toolbar101(int index){
 action(512);assert(mode==EDITBAR&&editPick==1&&!editCursor101());
 if(index<12&&!(index&1))action(32);
 for(int i=0;i<(index<12?index/2:index-6);i++)action(128);
 assert(editPick==index);action(1);
}
static void cursors101(void){
 static const int shapes[]={1,0,2,2,2,2,2,2,2,2,2,2,2,3};
 for(int speed=0;speed<=4;speed++)for(int i=0;i<14;i++){
  init();running=speed;elapsed=12345;assert(!editCursor101());toolbar101(i);
  if(i>=12){assert(mode==CHOICE&&!editCursor101());action(1);}
  assert(mode==MAP&&editCursor101()==shapes[i]&&running==speed&&elapsed==12345);
  action(2);assert(!editCursor101());
  assert(running==speed&&elapsed==12345);
 }
 puts("EDIT: all 14 tools, pointer, speed and partial day after selection and cancel OK");
}
static void autoDoze105(void){
 // Seed 10028 with river enabled puts a rock at (67,27) on owned land.
 Setup93 s;init();initialRegion93(&s);assert(previewWorld93(&s,10028));startFarm93(&s,-1);
 focus101(66,27);toolbar101(2);
 const int p=67*96+27,original=workTile(67,27);
 assert(rock101(p)&&tool==2);
 EXTRA.options&=~1;
 action(1);action(16);action(16);
 assert(drag&&survey(0)<0&&view[(27-Y)*32+67-X]==848+'X');
 action(2);action(32);action(32);
 EXTRA.options|=1;
 action(1);action(16);action(16);
 assert(drag&&survey(0)==3&&cost54==115);
 // Vehicles must keep seeing the rock until the player confirms.
 assert(workTile(67,27)==original&&rock101(p));
 u16 shown[3];
 for(int i=0;i<3;i++){
  shown[i]=view[(27-Y)*32+66+i-X];
  assert(shown[i]>=150&&shown[i]<=160);
 }
 u32 before=F.cash;
 action(1);assert(!drag&&before-F.cash==115&&running==2&&!rock101(p));
 for(int i=0;i<3;i++)assert(shown[i]==workTile(66+i,27));
 puts("AUTO DOZE: blocked when off, preview matches completed road and 115 charged when on");
}
static void rocks101(void){
 int seen=0,removed=0,blocked=0,covered=0;
 for(int farm=0;farm<8;farm++){
  init();N=farm;ui=0;
  for(int p=0;p<96*96;p++){
   int base=maps[farm*9216+p];
   if(base<535||base>538)continue;
   seen++;
   int x=p/96,y=p%96;
   focus101(x,y);
   int visible=view[(y-Y)*32+x-X]==naturalTile(p,base)&&hitField()<0&&hitDepot()<0&&
    hitSilo()<0&&stationAt(x,y)<0&&waterAt(x,y)<0&&animalAt(x,y)<0&&vehicleHere(x,y,-1)<0;
   if(!visible){
    u32 cash=F.cash;
    toolbar101(11);action(1);
    assert(!bit(JOBS.cleared,p)&&F.cash==cash);
    if(armed)action(2);
    action(2);blocked++;continue;
   }
   examine101(15,74);
   u32 cash=F.cash,expense=L.expense,ledger=EXTRA.ledger[0][9];
   if(!covered){
    // A hay sprite can cover a rock without changing its background tile.
    int s=freeStation();assert(s>=0);
    H.feeders[s]=(Supply){512,x,128+y};
    examine101(81,74);toolbar101(11);action(1);
    assert(armed&&!bit(JOBS.cleared,p)&&F.cash==cash&&H.feeders[s].qty==512);
    action(2);action(2);H.feeders[s]=(Supply){0};
    // Also cover the same underlying rock with a rendered road tile.
    u8 saved=state.works[N][p>>2];
    state.works[N][p>>2]|=1<<((p&3)*2);render();
    assert(workTile(x,y)!=naturalTile(p,base));
    examine101(5,74);toolbar101(11);action(1);
    assert(armed&&!bit(JOBS.cleared,p)&&F.cash==cash&&kind(p)==1);
    action(2);action(2);state.works[N][p>>2]=saved;covered=1;
   }
   toolbar101(11);assert(blueprint&&project==7&&!armed&&editCursor101()==2);
   F.cash=24;action(1);
   assert(F.cash==24&&sound==FX_UHOH&&!armed&&!bit(JOBS.cleared,p));
   F.cash=cash;action(1);
   assert(F.cash==cash-25&&sound==FX_BULLDOZE&&blueprint&&!armed);
   assert(bit(JOBS.cleared,p)&&!rock101(p)&&workTile(x,y)!=naturalTile(p,base));
   action(1);
   assert(F.cash==cash-25&&L.expense==expense+25&&EXTRA.ledger[0][9]==ledger+25);
   assert(!armed&&sound==FX_UHOH);
   action(2);assert(!blueprint&&!editCursor101());removed++;
  }
 }
 assert(removed&&covered&&seen==removed+blocked);
 printf("ROCK: 8 presets, %d tiles, %d examined and removed, %d blocked. Overlay, low cash and repeat OK\n",seen,removed,blocked);
}
static void buildings101(void){
 static const int pics[]={51,45,50};
 int checked[3]={0};
 for(int farm=0;farm<8;farm++){
  init();N=farm;
  for(int i=0;i<9;i++){
   focus101(HOMESITE/12*8+1+i%3,HOMESITE%12*8+1+i/3);
   examine101(12,67);
  }
  for(int site=0;site<H.siteN;site++){
   const u8 *s=H.sites[site];
   int kind0=s[0]-14;
   assert((unsigned)kind0<3);
   int w=kind0==1?2:1;
   for(int i=0;i<w*w;i++){
    focus101(s[1]+i%w,s[2]+i/w);
    examine101(89+kind0,pics[kind0]);checked[kind0]++;
   }
  }
 }
 assert(checked[0]&&checked[1]&&checked[2]);
 printf("EXAMINE: 72 house cells, %d pump, %d windmill, %d tower cells and portrait layouts OK\n",
        checked[0],checked[1],checked[2]);
}
static void hay101(void){
 init();toolbar101(8);assert(delivery==5);
 for(int x=14;x<80;x++)for(int y=10;y<85;y++){
  seek(x,y);if(deliveryError())continue;
  focus101(x,y);action(1);
  int s=stationAt(x,y),ox=X,oy=Y;
  assert(s>=0&&!delivery&&H.feeders[s].qty==512&&H.feeders[s].ytype==128+y);
  // OAM is hardware-only. Check the sprite source and visible viewport on both sides of L.
  for(int i=0;i<4;i++){
   action(512);assert(mode==(i%2?MAP:EDITBAR)&&!sheet&&!jet.screen);
   assert(X==ox&&Y==oy&&x-X>=4&&x-X<30&&y-Y>0&&y-Y<18);
   assert(stationAt(x,y)==s&&H.feeders[s].qty==512&&H.feeders[s].ytype==128+y);
  }
  examine101(81,74);
  puts("HAY: placement, toolbar round trips, viewport and sprite source OK");
  return;
 }
 assert(0&&"no hay placement site");
}
static void structures101(void){
 init();focus101(64,46);examine101(94,30);
 init();focus101(49,25);examine101(92,43);
 init();focus101(69,37);examine101(93,42);
 for(int n=0;n<6;n++){
  init();int xs[]={49,69,37,69,69,43},ys[]={25,37,35,25,27,33};
  focus101(xs[n],ys[n]);toolbar101(11);int count=H.siteN;
  action(1);assert(armed&&sheet==BG74_ILLUS&&portrait==74&&F.cash==40000);
  action(2);assert(!armed&&blueprint&&F.cash==40000&&!sheet&&H.siteN==count);
  action(1);action(1);
  assert(F.cash==39975&&!armed&&blueprint&&!sheet);
  if(n<2)assert(hitDepot()<0&&hitSilo()<0);
  else if(n==5)assert(hitField()<0);
  else{
   assert(waterAt(tx,ty)<0&&H.siteN==count-1);
   for(int k=0;k<32;k++)assert(H.order[k]<=H.siteN);
   assert(validPasture(&H,&EXTRA,&MORE));
  }
 }
 puts("EXAMINE: animal, shed, silo. Demolition: 6 DOS prompts, cancel, 25 cost and repeat OK");
}
int main(void){
 setbuf(stdout,NULL);
 cursors101();autoDoze105();rocks101();buildings101();hay101();structures101();
 return 0;
}
