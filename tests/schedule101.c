#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

// Drive the same key masks as mGBA. SCHEDULE stays open after A is released.
static void checkSchedule101(int focus){
 assert(mode==FIELD&&actions72==focus&&liveClock93());
 assert(sheet==(focus==FIXED102?BG74_ILLUS:19));if(focus==TOOLS101)assert(nr78==1);
}
static void openSchedule101(void){
 init();assert(mode==MAP&&N==0&&hitField()==I);
 action(1);checkSchedule101(0);
 assert(week==NOW&&!PLAN&&!DEAL&&pick==0);
 assert(view[2*32+2]==944&&view[2*32+26]==736);
 assert(view[5*32+1]==756&&view[5*32+2]==757);
 assert(view[8*32+3]==709&&schedulePhase102[1]==codeAt(NOW)-688);
 assert(view[6*32+1]==732&&view[6*32+2]==733&&view[7*32+1]==734&&view[7*32+2]==735);
 for(int i=0;i<16;i++)assert(view[(2+i/8)*32+8+2*(i&7)]==740+i);
 assert(view[5*32+3]==568+'A'&&view[5*32+11]==568+'S'&&view[5*32+19]==568+'O');
 assert(!examineKeys96(0,0));checkSchedule101(0);
}
static void chooseTool101(int index){
 action(128);checkSchedule101(TOOLS101);
 for(int i=0;i<index;i++)action(128);
 assert(cmd72==index);
 action(1);
}
static void checkPalette101(void){
 checkSchedule101(SEEDS101);
 for(int i=0;i<16;i++)assert(view[(2+i/8)*32+8+2*(i&7)]==740+i);
 assert(card==G(CROP)&&nr78==2&&view[2*32+26]==736);
 assert(rings78[1].x==63+16*(pick&7)&&rings78[1].y==15+8*(pick/8));
}
static void planCrops101(void){
 openSchedule101();
 int initial=I,crop=CROP,today=NOW;u32 cash=F.cash;
 // No secondary field reports, crop encyclopedia or calendar.
 action(8);checkSchedule101(0);action(4);checkSchedule101(0);
 action(64);checkSchedule101(TOOLS101);assert(cmd72==5);action(2);checkSchedule101(0);
 action(16);assert(I==initial&&week==today+4);action(32);assert(I==initial&&week==today);
 action(1);checkPalette101();
 int first=week;assert(first==today+1&&pick==crop);
 action(512);assert(week==first);
 int seen=0;
 for(int y=0;y<2;y++){
  for(int x=0;x<8;x++){checkPalette101();seen|=1<<pick;action(16);}
  action(128);
 }
 assert(seen==65535&&pick==crop);
 action(256);assert(week==first+1);action(2);checkSchedule101(0);
 assert(week==today&&!PLAN&&CROP==crop&&F.cash==cash);

 // An earlier planting rewrites subsequent weeks without charging now.
 action(1);action(16);int later=pick;action(256);action(1);checkSchedule101(0);
 assert(week==first+1&&PLAN==((week<<4)|later)&&codeAt(week)==832+later);
 action(512);action(1);action(128);int earlier=pick;action(1);checkSchedule101(0);
 assert(week==first&&PLAN==((week<<4)|earlier)&&!LATER(I)[0]&&codeAt(week+1)!=832+later);
 action(1);assert(pick==earlier);action(16);action(2);checkSchedule101(0);
 assert(codeAt(week)==832+earlier);
 action(1);action(16);int replacement=pick;action(1);
 assert(codeAt(week)==832+replacement&&!LATER(I)[0]);
 action(1);action(4);checkPalette101();
 assert(PLAN==((week<<4)|replacement)&&!LATER(I)[0]&&codeAt(week+1)!=832+later);
 action(2);checkSchedule101(0);assert(codeAt(week)==832+replacement);
 chooseTool101(4);checkSchedule101(0);
 assert(PLAN==((week<<4)|CUT72)&&codeAt(week)==209);
 action(256);assert(codeAt(week)==209&&!LATER(I)[0]);
 chooseTool101(4);assert(codeAt(week)==209&&codeAt(week+1)==209);
 assert(I==initial&&CROP==crop&&F.cash==cash&&NOW==today);
 action(2);assert(mode==MAP&&hitField()==initial);
}
static void toolsAndContract101(void){
 openSchedule101();
 int crop=CROP,price0=L.market[crop],before=contracts(crop);u32 cash=F.cash;
 assert(DATA[1]==4&&price0>0);
 for(int i=2;i<=3;i++){
  chooseTool101(i);checkSchedule101(0);assert(fieldTool72==i-1);
  int base=clip(week/4*4,228);
  for(int j=0;j<12;j++){
   int t=(48*L.profile+base+j)%240;
   assert(weekValue78[j]==clip(i==2?rainRows93(CLIM)[t]:tempRows93(CLIM)[t],255));
  }
 }
 chooseTool101(1);assert(!fieldTool72);
 chooseTool101(4);checkSchedule101(TOOLS101);assert(!PLAN);action(2);
 action(256);chooseTool101(5);checkSchedule101(TOOLS101);assert(!DEAL);action(2);
 chooseTool101(0);assert(week==NOW);
 chooseTool101(5);checkSchedule101(CONTRACT101);action(2);
 assert(!DEAL&&contracts(crop)==before);
 chooseTool101(5);action(1);checkSchedule101(0);
 assert(DEAL==price0&&contracts(crop)==before+1);
 L.market[crop]++;chooseTool101(5);action(1);
 assert(DEAL==price0&&contracts(crop)==before+1&&F.cash==cash);
 action(2);action(256);chooseTool101(4);
 checkSchedule101(0);assert(PLAN==(((NOW+1)<<4)|CUT72)&&DEAL==price0);

 openSchedule101();
 action(16);action(16);action(1);action(1);assert(PLAN&&PW72(PLAN)==NOW+8);
 chooseTool101(0);action(16);assert(week==NOW+4);
 chooseTool101(4);checkSchedule101(0);
 assert(PLAN==(((NOW+4)<<4)|CUT72)&&!LATER(I)[0]);
 for(int w=NOW+1;w<NOW+4;w++)assert(codeAt(w)!=209);
 for(int w=NOW+4;w<240;w++)assert(codeAt(w)==209);
 openSchedule101();action(256);chooseTool101(4);checkSchedule101(0);
 assert(PLAN==((week<<4)|CUT72)&&codeAt(week)==209);
 action(1);assert(week==NOW+1);action(2);assert(week==NOW+1&&codeAt(week)==209);
}
static void clockChanges102(void){
 openSchedule101();chooseTool101(5);checkSchedule101(CONTRACT101);
 NOW++;action(1);checkSchedule101(CONTRACT101);assert(!DEAL);
 action(2);action(1);checkSchedule101(0);assert(!PLAN);
 openSchedule101();action(1);checkPalette101();NOW=week;
 action(1);checkPalette101();assert(!PLAN);
 // The stale press above must not silently submit a different week.
 // Once the date refreshes, L stays at the first valid week.
 assert(week==NOW+1);action(512);assert(week==NOW+1);
 action(2);assert(!actions72&&week==NOW&&!PLAN);
 action(1);action(16);int chosen=pick;
 NOW=week;render();checkPalette101();
 assert(week==NOW+1&&pick==chosen&&!PLAN);
 action(512);assert(week==NOW+1);action(1);
 assert(PLAN==(((NOW+1)<<4)|chosen)&&!actions72);
 for(int n=0;n<4;n++){
  openSchedule101();L.buy=1;chooseTool101(6+n);checkSchedule101(0);
  assert(BED.care==1+n&&JOB54(I).paid&&alert==18&&view[19*32]==848+'S');
  u32 cash=F.cash;int qty=Q(21+n);
  chooseTool101(6+n);checkSchedule101(0);
  assert(alert==17&&view[19*32]==848+'N'&&sound==FX_UHOH);
  assert(F.cash==cash&&Q(21+n)==qty&&BED.care==1+n);jobDeadline();
  action(256);chooseTool101(6+n);checkSchedule101(TOOLS101);assert(!BED.care);
 }
}
static void harvestTool102(void){
 openSchedule101();
 chooseTool101(10);checkSchedule101(HARVEST102);
 action(1);checkSchedule101(FIXED102);assert(!PLAN&&sound==FX_UHOH);
 action(2);checkSchedule101(HARVEST102);
 action(256);action(1);checkSchedule101(FIXED102);assert(!PLAN&&nr78==0&&view[10*32+3]==568+'T');
 action(1);checkSchedule101(HARVEST102);action(2);checkSchedule101(0);
 openSchedule101();
 NOW=16;week=NOW;BED.anchor=14;G(CROP)=3;BED.rotation=CROP;
 assert(param[G(CROP)][0]==17&&!param[G(CROP)][1]);
 chooseTool101(10);assert(view[9*32+15]==568+'F');
 action(1);assert(!PLAN&&sound==FX_UHOH);
 action(256);action(256);action(1);
 checkSchedule101(HARVEST102);
 assert(PW72(PLAN)==19&&codeAt(17)!=440&&codeAt(18)==440&&codeAt(19)==209);
 action(2);checkSchedule101(0);
}
static void sprayFromMap101(void){
 for(int i=0;i<4;i++){
  init();L.buy=1;
  action(512);assert(mode==EDITBAR);
  for(int j=0;j<7;j++)action(128);
  assert(editPick==13);action(1);assert(mode==CHOICE);
  for(int j=0;j<i;j++)action(128);
  action(1);assert(mode==MAP&&target&&popupPick==i);
  action(1);assert(mode==MAP&&!target&&BED.care==i+1&&JOB54(I).paid);
 }
}
int main(void){
 planCrops101();toolsAndContract101();clockChanges102();harvestTool102();sprayFromMap101();
 puts("SCHEDULE: 16 crops, month scroll, overwrite/replace/cancel, SELECT guarded, forecasts, CUT, contract, fixed and flexible harvest, stale weeks, four SCHEDULE and four map sprays OK");
 return 0;
}
