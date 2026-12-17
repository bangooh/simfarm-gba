static void removePlot(int i){
  int last=--E.fields;JOB54(i)=JOB54(last);JOB54(last)=(Job){0};
  if(FIELD54(i)[2])E.pad=1;
  if(i!=last){
   for(int j=0;j<5;j++)FIELD54(i)[j]=FIELD54(last)[j];
   for(int j=0;j<8;j++)BARE54(i)[j]=BARE54(last)[j];PLOT54(i)=PLOT54(last);PLAN54(i)=PLAN54(last);DEAL54(i)=DEAL54(last);
  }
  for(int k=0;k<15;k++){LATER(i)[k]=LATER(last)[k];LATER(last)[k]=0;}PLAN54(last)=DEAL54(last)=0;
  if(I==last)I=i==last?0:i;
  for(int j=0;j<16;j++){MARKERS(i)[j]=MARKERS(last)[j];MARKERS(last)[j]=0;}
  if(!E.fields){I=0;PLOT54(0)=(Plot){0};}

}
#include "damage.h"
static void floodStep(void){
 EXT.town[0]++;surge();
 for(int i=E.fields-1;i>=0&&E.fields>1;i--){
  if(PLOT54(i).f[1]!=0&&PLOT54(i).f[1]!=4)continue;
  int x=FIELD54(i)[0],y=FIELD54(i)[1],lost=0;
  for(int a=0;a<8&&!lost;a++)for(int b=0;b<8;b++){
   if(floodAt((x+a)*96+y+b)==EXT.town[0]){lost=1;break;}
  }
  if(lost)removePlot(i);
 }
}
// Manual disasters. The 50 Hz clock advances only while the map runs.
#define HAZ EXT.danger
static int weatherTile(int p){
 if(HAZ[3]){int at=floodAt(p);if(at&&at<=EXT.town[0])return 54;}
 if(HAZ[2]&&dryAt(p))return 28;
 return 0;
}
static int treeAt(int x,int y){return (unsigned)x<96&&(unsigned)y<96&&(plantedTree(x*96+y)||(!reclaimed(x*96+y)&&(unsigned)(baseAt(x*96+y)-131)<16));}
static void startDanger(int);
// DOS 0x364bb. Random field and tornado placement use other generators.
static unsigned julyRisk91(void){
 unsigned mask=0;
 if((draw()&127)==0x31)mask=32;
 else if((draw()&255)==0x37)mask=1;
 if((draw()&63)==0x21)mask|=2;
 return mask;
}
static void weatherDamage(void){
 // DOS 0xBE42 -> 0x364BB always consumes the July rolls.
 // DISABLE stops the event at 0x36580, before any economic effect.
 if(L.day==6&&NOW/4==6){
  unsigned mask=julyRisk91();
  if(!JOBS.disabled){
   if(mask&32)startDanger(5);
   else if(mask&1)startDanger(0);
   if(mask&2)startDanger(1);
  }
 }
 if(HAZ[5])for(int i=0;i<E.fields;i++){
  int x=FIELD54(i)[0],y=FIELD54(i)[1],l=clip(x-2,95),r=clip(x+10,95),t=clip(y-2,95),b=clip(y+10,95),n=0;
  for(int j=l;j<r;j++)n+=treeAt(j,t)||treeAt(j,t+1)||treeAt(j,b)||treeAt(j,b-1);
  for(int j=t;j<b;j++)n+=treeAt(l,j)||treeAt(l+1,j)||treeAt(r,j)||treeAt(r-1,j);
  if(n<8&&PLOT54(i).f[15])PLOT54(i).f[15]--;
 }

 if(!(L.day&1))HAZ[4]=clip(HAZ[4]-2,255);
}
static int blocked91(int id){
 return HAZ[id]||((id==1||id==5)&&HAZ[0]);
}
// DOS 0x36580 tests the global switch before any price change.
// 0x3e3c0..0x3e41f then checks the menu entry and clears DISABLE,
// except for Locusts, whose menu handler requires a successful start.
// Menu ticks alone never simulate an event or change the saved farm.
static unsigned manualMarks102;
static void manualDanger91(int id){
 if((unsigned)id>=6){alert=17;return;}
 if(JOBS.disabled){
  if(id!=1){
   JOBS.disabled=0;
   if(!HAZ[id])manualMarks102|=1u<<id;
  }
  return;
 }
 // Preserve duplicate rejection before any price shock for manual input.
 if(blocked91(id)){alert=17;return;}
 startDanger(id);
}
// DOS 0xbe74, 0x1e1ae. Use previously unused Extension.focus for
// residual wind. Accept R90's even countdown on the first weekly tick.
static void weeklyWind91(int base){
 if(HAZ[5]>1){EXT.focus=HAZ[5];HAZ[5]=1;}
 L.wind=clip(base+EXT.focus,255);
 if(EXT.focus)EXT.focus--;
 if(!JOBS.disabled){
  if(L.wind>=35){int old=alert,active=blocked91(5);startDanger(5);if(active)alert=old;}
  if(L.wind>70&&!HAZ[0])startDanger(0);
 }
 if(HAZ[0]&&L.wind<70&&EXT.ticks[0]+256*EXT.ticks[1]>=1920){
  HAZ[0]=0;queue72(20);
 }
 if(HAZ[5]&&L.wind<35){HAZ[5]=0;queue72(57);}
}
// Weekly accumulator must be read before weeklySky resets it.
// R37+ saves count down from 9. DOS has two independent exit tests:
// at least four weeks with low moisture (0x36534) or over eight (0x37681).
static void weeklyHazards(void){
 int a=L.balance;
 if(HAZ[3]){
  HAZ[3]--;
  if(!HAZ[3]||(HAZ[3]<=5&&a<10)){queue72(56);HAZ[3]=0;EXT.town[0]=0;L.pad=0;}
 }else if(!JOBS.disabled&&a>13)startDanger(3);
 if(HAZ[2]&&a>2){queue72(58);HAZ[2]=0;L.pad=0;}
 else if(!JOBS.disabled&&a<0){int saved=alert;int active=HAZ[2];startDanger(2);if(active)alert=saved;}
}
// 0x3690A and 0x374AF both draw magnitudes, then signs from 0x824D.
static void newAxis(void){
 int dx=advance89(&LOCAL.stream)&1,dy=advance89(&LOCAL.stream)&1;
 EXT.dx=1+((advance89(&LOCAL.stream)&1)?-dx:dx);
 EXT.dy=1+((advance89(&LOCAL.stream)&1)?-dy:dy);
}
static void startDanger(int id){
 if(id>=2)for(int j=0;j<16;j++){
  int crop=G(j),s=shocks[crop][id==2?1:id==3?0:2],v=LOCAL.history[j][29];
  if(s&&s<16)LOCAL.history[j][29]=clip(v+(v>>s),4*biology[crop][0]);
 }
 if(blocked91(id)||(id==1&&!E.fields)){alert=17;return;}
 if(id==0||id>=4)HAZ[1]=0;
 manualMarks102&=~(1u<<id);
 HAZ[id]=1;
 if(id<2){
  EXT.phase=EXT.ticks[0]=EXT.ticks[1]=0;
  if(!id){
   // 0x368ee..0x36937 uses the map generator instead of the market draw.
   EXT.x=16+(advance89(&LOCAL.stream)&63);EXT.y=16+(advance89(&LOCAL.stream)&63);
   newAxis();
   sound=FX_TORNADO;
  }
  else{
   // 0x1b802 selects a one-based occupied field, treating zero as one.
   int index=smallDraw(E.fields);
   int j=index?index-1:0;
   EXT.x=EXT.fx=FIELD54(j)[0];EXT.y=EXT.fy=FIELD54(j)[1];sound=FX_SWARM;
  }
  if(!(EXTRA.options&2)){center(EXT.x,EXT.y);seek(EXT.x,EXT.y);}
 }else if(id==2){L.pad=0;}
 else if(id==3){HAZ[3]=9;EXT.town[0]=0;sound=FX_FLOOD;}
 else if(id==4){
  sound=FX_WIND; // DOS 0x365CB: wind.voc also accompanies frost.
  HAZ[4]=clip(temperature(NOW)-29,254)+1;
  for(int j=0;j<E.fields;j++)if(shocks[G(PLOT54(j).crop)][3])PLOT54(j).f[12]=clip(PLOT54(j).f[12]+255,65535);
 }else if(id==5){if(L.wind<30)EXT.focus=40-L.wind;sound=FX_WIND;}
 static const u8 ids72[]={52,55,53,54,49,48};queue72(ids72[id]);alert=19+id;
}
static int stormClock(void){return EXT.ticks[0]+256*EXT.ticks[1];}
static void stormTicks(int n){
 while(n--){
  if(HAZ[3]&&EXT.town[0]<139)floodStep();
  if(!HAZ[0]&&!HAZ[1])continue;
  int t=stormClock()+1;EXT.ticks[0]=t;EXT.ticks[1]=t>>8;
  // 0x37181: each animation frame waits for delta > 1, 2 or 4.
  // Damage runs on frame four, but 0x37401 checks expiry every frame.
  int step=running==4?2:running==3?3:5;
  if(++EXT.phase<4*step){
   if(HAZ[1]&&t>512&&EXT.phase%step==0)HAZ[1]=EXT.phase=0;
   continue;
  }
  EXT.phase=0;int x=EXT.x,y=EXT.y;
  if(HAZ[1]){
   strike(x+1,y+2,256);strike(x+2,y+2,256);strike(x+1,y+1,256);strike(x,y+1,256);
   EXT.x=EXT.fx+clip(x-EXT.fx+((advance89(&LOCAL.stream)&1)?1:-1),5);
   EXT.y=EXT.fy+clip(y-EXT.fy+((advance89(&LOCAL.stream)&1)?1:-1),5);
   if(t>512)HAZ[1]=0;
  }else{
   EXT.x=x=clip(x+EXT.dx-1,95);EXT.y=y=clip(y+EXT.dy-1,95);
   strike(x+1,y+2,256);
   if(y>86)EXT.dy=0;else if(y<10)EXT.dy=2;
   if((advance89(&LOCAL.stream)&15)==6)newAxis();
   // Only the weekly wind check at 0x1E228 requests tornado removal.
   // 0x36DA8 is a minimum lifetime, not an edge or timer expiration.
  }
 }
}
