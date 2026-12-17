#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

static void editWindow98(void){
 init();
 int x=tx,y=ty,ox=X,oy=Y;
 action(4);assert(ui);
 action(8);for(int i=0;i<7;i++)action(16);
 assert(mode==PAUSE&&win==7);
 action(1);assert(mode==MAP&&ui&&!sheet&&!blueprint);
 assert(tx==x&&ty==y&&X==ox&&Y==oy);
 action(512);assert(mode==EDITBAR);
 action(8);assert(mode==PAUSE&&win==7&&!drop);
 action(1);assert(mode==MAP&&ui&&!tool&&!target);
 action(8);action(64);
 for(int i=0;i<3;i++)action(16);
 action(1);assert(tab==4&&drop);
 for(int i=0;i<7;i++)action(128);
 action(1);assert(mode==MAP&&ui&&!sheet&&!blueprint&&tx==x&&ty==y);
}

static void openBuy98(void){
 action(8);assert(mode==PAUSE&&win==0);
 action(1);assert(mode==CATALOG&&sheet==1&&buyTab==BUY_ANIMALS&&buyIndex()==18);
 action(32);assert(buyIndex()==17);action(2);action(1);assert(buyIndex()==17);
 action(64);action(128);assert(buyIndex()==18);action(64);action(64);
 assert(buyTab==0&&buyIndex()==0);
}
static void buyTabs98(void){
 static const int first[]={0,25,17,8,21},count0[]={8,16,4,9,4};
 init();openBuy98();
 for(int t=0;t<5;t++){
  if(t==2){assert(buyChoice==1);action(32);}
  for(int i=0;i<count0[t];i++){
   assert(mode==CATALOG&&buyTab==t&&buyChoice==i&&buyIndex()==first[t]+i);
   if(t==0||t==3)assert(art==pics[first[t]+i]);
   action(16);
  }
  assert(buyChoice==0);action(32);assert(buyChoice==count0[t]-1);
  action(128);
 }
 assert(buyTab==0&&buyIndex()==0);
 action(32);assert(buyIndex()==7);
 action(4);assert(mode==CATALOG&&!jet.screen);
 action(1);assert(mode==MAP&&event72==29&&!jet.screen&&F.cash==34000&&F.bought[7]==1);
 int ap=JOBS.hangar-1;assert(ap>=0&&airportAt(ap)&&portrait==75);
 action(1);assert(!event72);action(8);action(1);assert(buyIndex()==7);
 action(1);assert(mode==MAP&&event72==19&&!jet.screen&&F.cash==34000&&!EXTRA.parked);
 action(1);seek(ap/12*8+5,ap%12*8+6);action(1);
 assert(jet.screen==1&&sheet==21&&!jet.row&&airCost(0)==255&&airCost(1)==5100);
 action(512);action(256);assert(JOBS.hangar==ap+1&&!EXTRA.parked&&jet.screen==1);
 action(1);assert(F.cash==33745&&JOBS.fuel==255);
 action(128);action(128);action(128);action(1);assert(jet.screen==2);
 action(2);assert(!jet.screen);
 init();N=2;homeField();render();openBuy98();action(32);action(1);
 assert(mode==MAP&&event72==26&&!JOBS.hangar&&portrait==74);action(1);assert(!event72);
 puts("CROP DUSTER: 6000 purchase, full or missing airport, parked plane, service, 255 fuel, takeoff and landing OK");
}

static void place98(int id){
 static const int price[]={800,2400,1200,1440,2250,2520,1000,2000,200};
 // SCEN2 has a free shoreline for the pump. SCEN3 has room for the large barn.
 init();N=id==14?2:3;homeField();render();openBuy98();action(128);action(128);action(128);
 for(int i=8;i<id;i++)action(16);
 int cost=price[id-8],sites=H.siteN,owned=Q(id);
 u32 cash=F.cash,expense=L.expense,ledger=EXTRA.ledger[0][9];
 assert(buyTab==3&&buyIndex()==id&&P(id)==cost);
 action(1);assert(mode==MAP&&!armed);
 if(id<14)assert(blueprint&&project==id-7&&!engineering);
 else assert(!blueprint&&engineering==id);
 action(2);assert(mode==CATALOG&&buyTab==3&&buyIndex()==id&&!engineering&&!blueprint);
 assert(F.cash==cash&&H.siteN==sites&&Q(id)==owned);
 action(1);
 // Pick an existing legal site without changing land or water flags.
 int p;
 for(p=0;p<9216;p++){
  int x=p/96,y=p%96;
  if(owner(parcelIndex(x,y))!=1)continue;
  seek(x,y);
  if(!(id<14?denied():siteError()))break;
 }
 if(p==9216)fprintf(stderr,"No site in SCEN%d for %s\n",N,label[id]);
 assert(p<9216);
 center(tx,ty);render();
 int x=tx,y=ty;
 assert(!sheet&&mode==MAP&&inside(x,y,X,Y,30,20));
 action(1);
 assert(mode==MAP&&tx==x&&ty==y&&!armed&&!engineering);
 assert(F.cash==cash-cost&&L.expense==expense+cost&&Q(id)==owned+1);
 assert(EXTRA.ledger[0][9]==ledger+cost);
 if(id<14){
  assert(blueprint);
  if(id<10)assert(hitSilo()>=0);
  else{int i=hitDepot();assert(i>=0&&D(i)[0]==id+56);}
  assert(view[(y-Y)*32+x-X]==bases[id-7]);
  action(1);assert(F.cash==cash-cost&&Q(id)==owned+1&&blueprint);
 }else{
  assert(H.siteN==sites+1&&waterAt(x,y)==sites&&H.sites[sites][0]==id);
  // Windmills are rendered as sprites on the GBA. The other sites use map tiles.
  if(id!=15)assert(view[(y-Y)*32+x-X]==(id==14?120+(L.day&1):481));
 }
}
int main(void){
 editWindow98();buyTabs98();
 for(int id=8;id<=16;id++)place98(id);
 puts("EDIT: icon, toolbar and Windows menu OK. BUY: 8 machines, 9 structures, cancel, placement, cash and ledger OK");
 return 0;
}
