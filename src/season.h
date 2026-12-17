// Native record interpretation, verified against the supplied DOS release.
static int week,pick,pickerWeek101;

#define DEAL DEAL54(I)
#define PLAN PLAN54(I)
static int divide(int a,int b){
 int out=0;
 while(a>=b){int m=b,q=1;while(m<=a-m){m+=m;q+=q;}a-=m;out+=q;}
 return out;
}
#define PW72(v) (((v)&4095)>>4)
#define CUT72 4096
#define HARVEST_END102 (CUT72|1)
static int planAt(int m,int i,int r,int plan){
 if(!plan)return 0;
 for(int j=0;j<15;j++){
  int p=SPLIT((&state),m,i,addon,later,24)[j];if(!p||(PW72(p))>r)break;plan=p;
 }
 return plan;
}
static int editPlan(int i,int w,int crop){
 u16 a[17];int n=0;
 for(int j=0;j<16;j++){
  // DOS 2E664..2E77D writes an entire rotation from w to week 239.
  // CUT does the same with bare land. Consuming one event (-1) and
  // booking a harvest keep the next planting intact.
  int v=j?LATER(i)[j-1]:PLAN54(i);
  if(v&&PW72(v)!=w&&(crop<0||crop==HARVEST_END102||PW72(v)<w))a[n++]=v;
 }
 if(crop>=0){
  if(n==16)return 0;
  int j=n++;while(j&&(PW72(a[j-1]))>w){a[j]=a[j-1];j--;}a[j]=(w<<4)|crop;
 }
 for(int j=n;j<16;j++)a[j]=0;
 PLAN54(i)=a[0];for(int j=1;j<16;j++)LATER(i)[j-1]=a[j];
 return 1;
}
static int schedule(int map,int index,int r,int plan){
 Plot *bed=&PICK54((&state),map,index,sim,beds);int start=bed->anchor,s=bed->rotation;
 // A harvest ends the crop rotation immediately after the marked week.
 if(plan){
  int end=planAt(map,index,r+1,plan);
  if((end&(CUT72|15))==HARVEST_END102&&PW72(end)==r+1)return 440;
 }
 plan=planAt(map,index,r,plan);if(plan&&r>=(PW72(plan))){if(plan&CUT72)return 209;start=PW72(plan);s=plan&15;}
 if(r<start)return 209;
 if(r==start)return 832+s;
 const u16 *p=param[state.local[map].active[s]];
 int w=p[0],h=p[1],age=r-start;
 if(h){
  age=r+48-h;while(age>=48)age-=48;
  return age?688+8*s+age/6:440;
 }
 while(age>=w+2)age-=w+2;
 if(age==0)return 832+s;
 if(age>w)return 440;
 return 688+8*s+divide(age-1,(w+5)/7);
}

static int codeAt(int r){
 if(DEAL&&r==NOW)return 198;
 return schedule(N,I,r,PLAN);
}
static int earliest(void){return NOW+1;}
static int contracts(int s){
 int n=0;for(int i=0;i<E.fields;i++)if(PLOT54(i).crop==s&&DEAL54(i))n++;return n;
}
static void dateAt(int x,int y,int r){
 int a=r/48;number(x,y,year[N]+L.years+a);
 number(text(x+5,y,"M"),y,1+(r-a*48)/4);
 number(text(x+9,y,"W"),y,1+(r&3));
}
static void pair(int x,int y,const char*s,int v){number(text(x,y,s),y,v);}
#include "value.h"
#include "risk.h"
#include "operations.h"
static int requestCare103(int,int);
#include "exchange.h"
// SCHEDULE keeps the active field, week strip and gauges on screen while
// selecting a crop or confirming a contract. Only A commits a choice.
enum { TOOLS101=1, SEEDS101, CONTRACT101, HARVEST102, FIXED102 };
static int planned101(void){
 int z=planAt(N,I,week,PLAN);
 return z&&PW72(z)==week?z:0;
}
// A harvest ends the current rotation in the following slot. Never
// replace a different sowing already booked for that slot.
static int harvestSlot105(void){
 if(week<=NOW||week>=239||schedule(N,I,week,PLAN)==209)return 0;
 int next=planAt(N,I,week+1,PLAN);
 return !next||PW72(next)!=week+1||(next&CUT72);
}
static void schedulePicker101(void){
 clear(19,1);
 if(actions72==HARVEST102){
  int fixed=param[G(CROP)][1],canSet=!fixed&&harvestSlot105();
  text(0,19,fixed?"FIXED WEEK":week<=NOW?"FUTURE WK":
               !canSet?"NO HARVEST":alert==5?"PLAN FULL":"HARVEST");
  text(11,19,fixed?"B:BACK A:INFO":canSet?"L/R:MON B:BACK A:OK":"L/R:MON B:BACK");
 }else if(actions72==SEEDS101){
  ring78(78+9*(pick&7),13+9*(pick/8),10,10);
  text(0,19,alert==5?"PLAN FULL":cropName[G(pick)]);
  text(13,19,"L/R:4W B:ESC A:OK");
 }else{
  text(1,19,DEAL?"CONTRACT ACTIVE      B:BACK":week!=NOW?"TODAY ONLY           B:BACK":DATA[1]==4?"B:CANCEL       A:LOCK PRICE":"NO STANDING CROP     B:BACK");
 }
}
// DOS 2E191..2E20B only locks the current crop in the current week.
// The contract does not prohibit changing subsequent weeks.
static int canContract103(void){
 return week==NOW&&DATA[1]==4&&!DEAL;
}
static int cutSchedule102(void){
 return week>NOW&&editPlan(I,week,CUT72);
}
// Only the two weather controls, sixteen crops, six tools and two
// buttons are selectable. Portraits are previews, never focus targets.
enum { FIRST_CROP110=11 };
static int moveTop110(int cmd,int h,int d){
 if(cmd>=FIRST_CROP110){
  int i=cmd-FIRST_CROP110;
  if(d)return FIRST_CROP110+(i&7)+(d>0?8:0);
  if(h<0&&!(i&7))return 3;
  if(h>0&&(i&7)==7)return i<8?10:7;
  return cmd+h;
 }
 // Keep the original command IDs. ID 1 was the CROP portrait.
 static const u8 adjacent[][4]={
  {6,0,0,4},{0},{2,3,2,2},{2,FIRST_CROP110,3,3},{9,4,0,4},
  {10,6,5,8},{5,0,6,9},{FIRST_CROP110+15,8,10,7},
  {7,9,5,8},{8,4,6,9},{FIRST_CROP110+7,5,10,7}
 };
 return adjacent[cmd][d?2+(d>0):(h>0)];
}
static void openPlant110(int selected){
 int lo=earliest();
 if(week<NOW||lo>=240){sound=FX_UHOH;return;}
 pickerWeek101=week;
 if(week<lo)week=lo;
 int plan=planned101();
 pick=selected>=0?selected:plan&&!(plan&CUT72)?plan&15:CROP;
 actions72=SEEDS101;
}
static void scheduleKey101(int k,int h,int d){
 // The field calendar has four weeks per month.
 int delta=h*((k&768)?4:1);
 if(actions72==FIXED102){
  if(k&3)actions72=HARVEST102;
  return;
 }
 if(actions72==HARVEST102){
  if(k&2){actions72=0;return;}
  if(h)week=clip(week+delta,239);
  if(!(k&1))return;
  // The DOS tool tests the standing crop, then writes 440 at the
  // selected week (2E46A..2E4E0). No minimum maturity test is made.
  if(param[G(CROP)][1]){actions72=FIXED102;sound=FX_UHOH;return;}
  if(!harvestSlot105()){sound=FX_UHOH;return;}
  if(!editPlan(I,week+1,HARVEST_END102)){alert=5;sound=FX_UHOH;}
  return;
 }
 if(actions72==SEEDS101){
  if(k&2){week=pickerWeek101;actions72=0;return;}
  if(k&768){int lo=earliest();if(lo<240)week=lo+clip(week+delta-lo,239-lo);return;}
  if(h||d){
   int target=moveTop110(FIRST_CROP110+pick,h,d);
   if(target<FIRST_CROP110){
    week=pickerWeek101;actions72=TOOLS101;cmd72=target;return;
   }
   pick=target-FIRST_CROP110;
  }
  if(k&1){
   if(week<earliest()){sound=FX_UHOH;return;}
   if(editPlan(I,week,pick))actions72=0;else alert=5;
  }
  return;
 }
 if(actions72==CONTRACT101){
  if(h)week=clip(week+delta,239);
  else if(k&2)actions72=0;
  else if((k&1)&&canContract103()){DEAL=L.market[CROP];actions72=0;}
  return;
 }
 if(actions72==TOOLS101){
  if(k&2){armed111=0;actions72=0;}
  else if(k&240){
   int next=moveTop110(cmd72,h,d);
   if(d>0&&(armed111||next==cmd72)){
    actions72=0;
    if(armed111==5){actions72=CONTRACT101;armed111=0;}
    else if(armed111==10){actions72=HARVEST102;armed111=0;}
    else if(armed111>=FIRST_CROP110&&week<earliest()&&earliest()<240)week=earliest();
   }else if(next!=cmd72){cmd72=next;armed111=0;}
  }else if(k&1){
   if(!cmd72)week=NOW;
   else if(cmd72==2||cmd72==3)fieldTool72=fieldTool72==cmd72-1?0:cmd72-1;
   else armed111=cmd72;
  }
  return;
 }
 if(armed111){
  if((k&2)||d<0){actions72=TOOLS101;cmd72=armed111;armed111=0;return;}
  if(h)week=clip(week+delta,239);
  else if(k&1){
   if(armed111>=FIRST_CROP110){
    if(week<earliest()){sound=FX_UHOH;return;}
    if(!editPlan(I,week,armed111-FIRST_CROP110)){alert=5;return;}
    pick=armed111-FIRST_CROP110;
   }else if(armed111==4){
    if(!cutSchedule102()){sound=FX_UHOH;return;}
    sound=FX_COMPBEEP;
   }else{
    if(week!=NOW){sound=FX_UHOH;return;}
    alert=requestCare103(I,armed111-5)?18:17;
    if(alert==17)sound=FX_UHOH;
   }
   armed111=0;
  }
  return;
 }
 if(k&2){mode=MAP;return;}
 if(k&768)week=clip(week+delta,239);
 else if(d){actions72=TOOLS101;cmd72=d>0?0:5;}
 else if(h)week=clip(week+delta,239);
 else if(k&1)openPlant110(-1);
}
static void seasonView(void){
 exchangeView();
}
static void seasonKey(int k,int d){
 if(k&240){row=wrap(row/4+d,4)*4+wrap(row%4+!!(k&16)-!!(k&32),4);sound=FX_CLICK;}
 else if(k&1)sound=0;
}
