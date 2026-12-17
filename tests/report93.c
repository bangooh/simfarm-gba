#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Exercise the window bar with actual key masks. Tests start on a running
// scenario, independent of the cold-boot title/region chooser.
static void window93(int index,int expected) {
 desktop();
 for(int i=0;i<index;i++)action(16);
 action(1);
 assert(mode==expected);
}
static void balance105(void){
 // An immediate full repayment is a cash movement, not an interest charge.
 init();N=0;homeField();
 assert(borrowCash(1000)&&settle());
 Report81 paid=report81();
 assert(paid.cost[7]==1000&&paid.spent==0&&paid.sales==0);
 assert(!H.debt&&!H.installment&&F.cash==40000);
 // DOS SCEN0, August week 2. Compare both columns at the same week,
 // before the livestock valuation changes.
 init();N=0;homeField();
 FarmAssets105 a=farmAssets105();
 assert(a.machinery==17300&&a.land==644764&&a.herd==3712);
 assert(F.cash==40000&&F.cash+propertyValue105(a)==705776);
 buyPlane101();a=farmAssets105();
 assert(aircraftCount102()==1&&F.cash==34000&&a.machinery==23300);
 assert(report81().cost[1]==6000&&F.cash+propertyValue105(a)==705776);
 sellAsset97(598,quoteAsset(598));a=farmAssets105();
 assert(!aircraftCount102()&&F.cash==40000&&a.machinery==17300);
 assert(F.cash+propertyValue105(a)==705776);
 init();N=0;homeField();
 action(1);action(128);action(64);action(1);action(128);action(1);
 int crop=CROP;
 assert(mode==FIELD&&DEAL==2080&&contracts(crop)==1);
 assert(F.cash==40000&&F.cash+propertyValue105(farmAssets105())==705776);
 // Mark-to-market changes do not add the locked unit price to assets.
 L.market[crop]=1230;
 assert(DEAL==2080&&F.cash+propertyValue105(farmAssets105())==705776);
 // Settle a mature undamaged crop. DOS yield rounding gives 7,903 at
 // the contracted rate and 4,673 at today's rate.
 DATA[3]=param[G(crop)][0];DATA[4]=DATA[12]=0;
 collect(I,-1);
 assert(!contracts(crop)&&F.cash==47903&&BOOK81.gains==3230&&!BOOK81.losses);
 puts("0.9.0: DOS balance totals, crop duster purchase and sale, open contract and realized gain OK");
}
static void examine96(void){
 init();N=0;mode=MAP;homeField();render();
 int x=tx,y=ty;
 for(int i=0;i<5;i++)action(32);
 int roadX=tx,roadY=ty;
 u16 before[640];memcpy(before,view,sizeof(before));
 for(int cycle=0;cycle<3;cycle++){
  action(1);assert(mode==EXAM72&&sheet==BG74_ILLUS&&pic72==74&&!liveClock93());
  u16 expected[640];memcpy(expected,view,sizeof(expected));
  for(int held=1;held<1024;held+=2){
   assert(!examineKeys96(held,held&~1));
   assert(mode==EXAM72&&tx==roadX&&ty==roadY&&!memcmp(expected,view,sizeof(expected)));
  }
  int also=cycle==0?0:cycle==1?8:18;
  assert(!examineKeys96(also,also));
  assert(mode==MAP&&!sheet&&tx==roadX&&ty==roadY&&!examCached96);
  assert(!memcmp(before,view,sizeof(before)));
 }
 action(4);assert(ui);memcpy(before,view,sizeof(before));
 action(1);assert(mode==EXAM72&&examCached96);
 examineKeys96(0,0);assert(!memcmp(before,view,sizeof(before)));
 action(4);assert(ui);
 action(16);action(33);assert(mode==EXAM72&&!examCached96);
 examineKeys96(0,0);assert(mode==MAP&&tx==roadX&&ty==roadY);
 mode=EXAM72;pic72=34;inspectId72=40;render();
 assert(sheet==BG74_ILLUS&&!examineKeys96(1,0)&&mode==EXAM72);
 assert(!examineKeys96(0,0)&&mode==MAP&&!sheet);
 seek(x,y);action(1);assert(mode==FIELD);
 assert(examineKeys96(0,0)==0&&mode==FIELD&&examineKeys96(2,2)==2);
 action(128);action(2);assert(mode==MAP);
 puts("EXAMINE: hold, release, repeated use, chords, illustration and normal field window OK");
}
int main(void){
 balance105();
 init();
 homeField();
 for(int j=0;j<15;j++)assert(strlen(toolLabels99[j])<=15);
 mode=EDITBAR;editPick=14;action(1);
 assert(mode==EDITBAR&&toolHelp99);
 assert(!examineKeys96(17,16)&&toolHelp99);
 assert(!examineKeys96(0,0)&&!toolHelp99&&editPick==14);
 action(8);
 for(int j=0;j<9;j++){win=j;action(4);assert(mode==PAUSE&&win==j);}
 openWindow93(9);assert(mode==EXPERT&&reading54&&!topic54);
 assert(marks72[4]==611&&marks72[5]==619&&marks72[6]==603);
 puts("R99: hold and release toolbar help, SELECT on nine icons, Farm Expert index and topics OK");
 action(2);assert(mode==EXPERT&&!reading54);
 for(int topic=0;topic<6;topic++){
  topic54=topic;action(1);assert(reading54&&sound==FX_CLICK);
  action(1);assert(sound==(topic?FX_ROOSTER:0)&&!page54);
  if(topic)assert(sheet==BG74_EXPERT102&&view[2*32+12]==740&&portrait>=0&&portrait<80);
  action(2);assert(!reading54&&sound==FX_CLICK);
 }
 puts("R102: index and five DOS Farm Expert portrait sounds OK");
 action(2);assert(mode==PAUSE);
 for(int farm=0;farm<8;farm++){
  N=farm;
  homeField();
  window93(2,REPORT);
  assert(sheet==BG74_EVAL);
  // EVAL meters now use dedicated background pixels at y=6+16*i.
  for(int i=0;i<5;i++)for(int y=0;y<2;y++)for(int x=14;x<24;x++)
   assert(view[(1+i*2+y)*32+x]==(i*2+y)*30+x);
  for(int i=0;i<8;i++)if(problems75&(1<<i))assert(view[(14+2*(i&1))*32+4+2*(i>>1)]==680+4*i);
  for(int j=0;j<count75;j++){
   int x=19+2*(j>>1),y=14+2*(j&1);
   assert(view[y*32+x]==712+4*j);
   assert(view[(y+1)*32+x+1]==715+4*j);
   assert(x>=16 && x+2<=29);
  }
  u16 expect[640];
  memcpy(expect,view,sizeof(expect));
  int day=L.day,week0=NOW;
  const int keys[]={4,16,32,256,512};
  for(unsigned i=0;i<sizeof(keys)/sizeof(*keys);i++){
   action(keys[i]);
   assert(mode==REPORT&&sheet==BG74_EVAL);
   assert(!memcmp(expect,view,sizeof(expect)));
   assert(L.day==day&&NOW==week0&&N==farm);
  }
  pending72[N]=1;render();
  assert(sheet==BG74_ILLUS&&mode==REPORT&&event72);
  action(1);assert(!event72&&mode==REPORT&&sheet==BG74_EVAL);
  assert(!memcmp(expect,view,sizeof(expect)));
  action(2);assert(mode==PAUSE);
  action(1);assert(mode==REPORT);action(1);assert(mode==PAUSE);
  window93(4,WEATHER);
  action(1);action(256);
  assert(mode==WEATHER&&L.day==day&&NOW==week0);
  action(2);assert(mode==PAUSE);
  mode=MAP;action(2);action(64);action(1);action(1);
  assert(inWeatherPopup());action(2);assert(inForecast());action(2);
  action(2);assert(mode==MAP);
  if(H.size){
   int j=0;while(j<H.size&&(AN(j).flags&4))j++;
   if(j<H.size){
    seek(AN(j).x,AN(j).y);action(1);
    assert(mode==EXAM72&&L.day==day&&NOW==week0);
    assert(!examineKeys96(0,0)&&mode==MAP);
   }
  }
  window93(1,SILOS);action(2);assert(mode==PAUSE);
  action(2);assert(mode==MAP);
  due75[N]=1;timers75();
  assert(mode==REPORT&&sheet==BG74_EVAL&&auto75);
  action(4);assert(mode==REPORT&&auto75);
  if(farm==0){for(int i=1;i<YEAR75;i++)timers75();assert(auto75);timers75();}
  else action(farm&1?1:2);
  assert(!auto75&&mode==MAP&&L.day==day&&NOW==week0);
 }
 examine96();
 puts("R96 all 8 scenarios: manual/annual Evaluation, Weather, livestock, sale return paths and help OK");
 return 0;
}
