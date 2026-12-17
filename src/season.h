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
 for(int x=15;x<29;x++)view[9*32+x]=880;
 if(actions72==HARVEST102){
  int fixed=param[G(CROP)][1],canSet=!fixed&&harvestSlot105();
  text(15,9,fixed?"FIXED WEEK":week<=NOW?"FUTURE WK":
               !canSet?"NO HARVEST":alert==5?"PLAN FULL":"HARVEST");
  text(0,19,fixed?LR ":MON L/R:WK B:BACK A:INFO":
            canSet?LR ":MON L/R:WK B:BACK A:SET":LR ":MON L/R:WK B:BACK");
 }else if(actions72==SEEDS101){
  ring78(63+16*(pick&7),15+8*(pick/8),10,10);
  text(15,9,alert==5?"PLAN FULL":cropName[G(pick)]);
  text(0,19,UD LR ":CROP L/R:WK B:BACK A:SET");
 }else{
  text(15,9,DEAL?"LOCKED":"MARKET");dollars79(29,9,DEAL?DEAL:L.market[CROP]);
  text(1,19,DEAL?"CONTRACT ACTIVE      B:BACK":week!=NOW?"TODAY ONLY             B:BACK":DATA[1]==4?"B:CANCEL       A:LOCK PRICE":"NO STANDING CROP     B:BACK");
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
static void scheduleKey101(int k,int h,int d){
 if(actions72==FIXED102){
  if(k&3)actions72=HARVEST102;
  return;
 }
 if(actions72==HARVEST102){
  if(k&2){actions72=0;return;}
  if(h)week=clip(week+(k&768?h:4*h),239);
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
  if(k&768){int lo=earliest();if(lo<240)week=lo+clip(week+h-lo,239-lo);return;}
  if(d)pick^=8;
  if(h)pick=(pick&8)+wrap((pick&7)+h,8);
  if(k&1){
   if(week<earliest()){sound=FX_UHOH;return;}
   if(editPlan(I,week,pick))actions72=0;else alert=5;
  }
  return;
 }
 if(actions72==CONTRACT101){
  if(k&2)actions72=0;
  else if((k&1)&&canContract103()){DEAL=L.market[CROP];actions72=0;}
  return;
 }
 if(actions72==TOOLS101){
  if(k&2)actions72=0;
  else if(d||h)cmd72=wrap(cmd72+d+h,11);
  else if(k&1){
   actions72=0;
   if(!cmd72)week=NOW;
   else if(cmd72<=3)fieldTool72=cmd72-1;
   else if(cmd72==4){
    if(cutSchedule102())sound=FX_COMPBEEP;
    else{sound=FX_UHOH;actions72=TOOLS101;}
   }else if(cmd72==5)actions72=week==NOW?CONTRACT101:TOOLS101;
   else if(cmd72==10){actions72=HARVEST102;fieldTool72=0;}
   else if(week==NOW){
    alert=requestCare103(I,cmd72-5)?18:17;
    if(alert==17)sound=FX_UHOH;
   }
   else{sound=FX_UHOH;actions72=TOOLS101;}
  }
  return;
 }
 if(k&2){mode=MAP;return;}
 if(k&768)week=clip(week+h,239);
 else if(d){actions72=TOOLS101;cmd72=d>0?0:5;}
 else if(h)week=clip(week+4*h,239);
 else if(k&1){
  int lo=earliest();
  if(week<NOW||lo>=240){sound=FX_UHOH;return;}
  pickerWeek101=week;
  if(week<lo)week=lo;
  int plan=planned101();
  pick=plan&&!(plan&CUT72)?plan&15:CROP;
  actions72=SEEDS101;
 }
}
static void seasonView(void){
 exchangeView();
}
static void seasonKey(int k,int d){
 if(k&240){row=wrap(row/4+d,4)*4+wrap(row%4+!!(k&16)-!!(k&32),4);sound=FX_CLICK;}
 else if(k&1)sound=0;
}
