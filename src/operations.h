// Farm operations. One invocation of nextDay processes one DOS calendar day.
static unsigned draw(void){
 unsigned x=L.rng;L.rng=(x>>1)^((x&1)?0x3500:0);return L.rng;
}
static int smallDraw(int limit){
 int x=L.small;
 x=(x>>1)^((x&1)?184:0);L.small=x;
 while(x>limit)x=(x>>1)^((x&1)?184:0);
 return x==limit?0:x;
}
static void marketTick(void){
 if((draw()&15)>=13)L.trend=smallDraw(3);
 for(int s=0;s<16;s++){
  int p=LOCAL.history[s][29],base=biology[G(s)][0];
  int d=draw()&7,delta=(p>>3)*(draw()&3);
  p+=d<=(L.trend==0?3:L.trend==1?1:5)?delta:-delta;
  if(p>2*base)p=2*base;
  if(p<base/2)p=base/2;
  if(p<10){p=10;L.trend=1;}
  for(int t=0;t<29;t++)LOCAL.history[s][t]=LOCAL.history[s][t+1];
  LOCAL.history[s][29]=p;L.market[s]=p;L.seed[s]=p<20?5:p/4;
 }
}
static int debit(int amount){
 if(F.cash<(u32)amount)return 0;
 F.cash-=amount;L.expense+=amount;return 1;
}
static void credit(unsigned amount){
 L.income+=amount;L.sold++;
 F.cash=clip(F.cash+amount,9999999);
}
static void machineSale81(unsigned amount){
 BOOK81.machines+=amount;credit(amount);
}
static int takeStock(int id){
 if(Q(id)<=0)return 0;
 int used=0;
 for(int b=0;b<E.stores&&!used;b++)for(int k=0;k<D(b)[3];k++){
  if(EXTRA.phase&&EXTRA.phase<4&&EXTRA.source==b*12+k)continue;int extra=BIN(b)[k];
  if(extra==id+1){BIN(b)[k]=0;used=1;break;}
  if(!extra&&!LOST(b)&&!(RELEASED(b)[k>>3]&(1<<(k&7)))&&!freecell(b,k)&&INITIAL(b,k)==id+1){
   RELEASED(b)[k>>3]|=1<<(k&7);used=1;break;
  }
 }
 if(!used&&EXTRA.phase&&EXTRA.phase<4&&EXTRA.barrel==id+1)return 0;
 if(F.bought[id])F.bought[id]--;else L.consumed[id]++;
 return 1;
}
static int retired(int i){return state.usage[i]==255&&state.wear[i]==255;}
static int supply(int id,int dollars){
 if(takeStock(id))return 1;if(!L.buy||!debit(dollars))return 0;EXTRA.ledger[0][id>=25?5:6]+=dollars;return 1;
}
static void resetCrop(int i,int growing,int age){
 for(int j=0;j<8;j++)BARE54(i)[j]=0;
 Plot*p=&PLOT54(i);u16*f=p->f;
 f[1]=growing?4:0;f[2]=0;f[3]=age;f[4]=f[5]=f[12]=0;
 DEAL54(i)=0;p->tile=growing?688+8*p->crop:36;
}
static void plant(int i,int s){
 Plot*p=&PLOT54(i);u16*f=p->f;
 if(!supply(25+s,L.seed[s]+20)){
  resetCrop(i,0,0);p->last=4;L.failed++;return;
 }
 LOCAL.history[s][29]-=(short)LOCAL.history[s][29]>>2;
 int same=p->crop==s;p->crop=s;resetCrop(i,0,0);
 for(int j=0;j<3;j++){
  int k=j<2?1-j:j;
  f[8+k]=same?f[8+k]-(f[8+k]>>2):0;
  int r=draw()&255;
  p->roll[k]=clip((r?r:1)-pressure[G(s)][k],64);
 }
 f[1]=3;p->tile=12;p->last=1;
}
// New games select three independent regional DAT profiles. Legacy saves
// retain the SSM weather (0) or their old GBA designer profile (1..8).
#include "climate93.h"
#define CLIM (JOBS.climate>=128?JOBS.climate:JOBS.climate?JOBS.climate-1:N)
static inline const u8 *rainRows93(int c){return c>=128?rain93[c&3]:rainfall[c];}
static inline const u8 *tempRows93(int c){return c>=128?temp93[(c>>2)&3]:temps[c];}
static inline const u8 *windRows93(int c){return c>=128?wind93[(c>>4)&3]:winds[c];}
static int temperature(int r){return tempRows93(CLIM)[(r+48*L.profile)%240];}
static int delayOf(Plot*p){
 int need=param[G(p->crop)][2];return need?(signed char)divide(p->f[4],need+2):0;
}
static void growPlot(int i){
 Plot*p=&PLOT54(i);u16*f=p->f;
 if(f[1]!=4||f[2]!=(NOW&3))return;
 int c=G(p->crop),t=temperature(NOW);
 const u16 *a=param[c];const u8*r=pressure[c];
 f[2]=(f[2]+1)&3;
 if(a[2]){
  int heat=t>a[3]?7*(t-a[3]):0;
  int debt=f[4]+a[2]-heat;f[4]=debt>0?debt:0;
 }
 if(a[4]&&t<45)f[5]++;
 f[7]=f[15];
 int out=f[6]<a[5]-2*f[13]||f[6]>=a[6]+2*f[14];
 f[12]=risk(c,f,p->roll,out?draw():0);
 f[15]=clip(f[15]-r[5],255);
 for(int j=0;j<3;j++)f[8+j]=clip(f[8+j]+(p->roll[j]>>(r[j]?2:0)),255);
 if(f[3]++>=a[0]){
  if(!a[1]){resetCrop(i,0,0);p->last=6;L.failed++;}
  return;
 }
 int step=(a[0]+6)/7;
 int stage=clip(divide(f[3]-delayOf(p)+step/2,step),7);
 p->tile=688+p->crop*8+stage;
}
static int siloFor(int i){
 int best=-1,distance=20000;
 for(int k=0;k<E.capacity;k++)if(!BROKEN54(k)&&!LOT54(k)){
  int dx=SILO54(k)[0]-FIELD54(i)[0],dy=SILO54(k)[1]-FIELD54(i)[1];
  int d=dx*dx+dy*dy;
  if(d<distance){best=k;distance=d;}
 }
 return best;
}
static int lotPrice(int k){
 int s=LOT54(k)-1;if(s<0)return 0;
 u32 gross=(u16)(param[G(s)][8]*(L.market[s]/10));
 return QUALITY54(k)>51000?0:(gross*(65535-QUALITY54(k)))>>16;
}
static void collect(int i,int bin){
 Plot*p=&PLOT54(i);u16*f=p->f;
 int s=p->crop,c=G(s),locked=DEAL54(i);const u16*a=param[c];
 Assessment v=assess(a[0],f[3]-delayOf(p),f[12],a[8],locked?locked:L.market[s]);
 if(locked){
  int market=assess(a[0],f[3]-delayOf(p),f[12],a[8],L.market[s]).sale;
  if(market>v.sale)BOOK81.losses+=market-v.sale;
  else BOOK81.gains+=v.sale-market;
  bin=-1;
 }
 L.picked++;

 if(!v.sale){p->last=6;L.failed++;}
 else if(bin>=0){
  LOT54(bin)=s+1;QUALITY54(bin)=v.loss;L.stored++;p->last=3;
 }else{EXTRA.ledger[0][0]+=v.sale;credit(v.sale);p->last=2;}
 resetCrop(i,biology[c][2],biology[c][1]);
}
static void careFor(int i){
 Plot*p=&PLOT54(i);u16*f=p->f;int k=p->care-1;p->care=0;
 if(!k)f[7]=f[15]=255;
 else{
  f[11]=clip(f[11]+32,255);
  int j=k-1;
  f[8+j]=0;p->roll[j]>>=2;
 }
 p->last=8;
}
static void updateHome89(void){
 int tier54=homeTier(F.cash,LOCAL.tier);
 if(!H.debt&&LOCAL.tier!=tier54&&alert!=3&&!(EXTRA.options&4))houseNotice=tier54-LOCAL.tier;
 if(!H.debt)LOCAL.tier=tier54;
}
static void advanceYear(void){
 updateHome89();
 BOOK81=(Books81){0};
 MORE.rainDays[1]=MORE.rainDays[0];MORE.rainDays[0]=0;
 for(int j=0;j<12;j++){EXTRA.ledger[1][j]=EXTRA.ledger[0][j];EXTRA.ledger[0][j]=0;}NOW=0;L.years++;L.profile=wrap(L.profile+1,5);
 for(int i=0;i<E.fields;i++){
  Plot*p=&PLOT54(i);
  while(PLAN54(i)&&(PW72(PLAN54(i)))<48){
   p->anchor=PLAN54(i)&CUT72?300:PW72(PLAN54(i));p->rotation=PLAN54(i)&15;editPlan(i,PW72(PLAN54(i)),-1);
  }
  int plan=PLAN54(i);
  if((PW72(plan))==48&&!(plan&CUT72))editPlan(i,48,-1);
  if(PLAN54(i))PLAN54(i)-=768;
  for(int j=0;j<15;j++)if(LATER(i)[j])LATER(i)[j]-=768;
  if((PW72(plan))==48&&!(plan&CUT72)){p->anchor=0;p->rotation=plan&15;continue;}

  if(p->anchor==300)continue;
  p->anchor-=48;
  int cycle=param[G(p->rotation)][0]+2;
  if(param[G(p->rotation)][1])p->anchor=-1;
  else while(p->anchor < -cycle)p->anchor+=cycle;
 }
}
#include "weather.h"
#include "flow.h"
static void animalSteps(int);
static void herdDay(void);
static void vehicleSteps(int);
static void fleetWeek(void);
static void jobDeadline(void);
static void bankWeek(void);
static void stormTicks(int);
static void weatherDamage(void);
static void weeklyHazards(void);
static void contestWeek(void);
static void streetSpawn89(void);
// DOS EXE 0xCC1B..0xCC3F adds the *new* month times four before
// 0xCDED wraps December to zero. The 16-bit comparison is signed.
static void closeWeek91(void){
 ++NOW;
 if(!(NOW&3)){
  u16 seed=(u16)(L.rng+NOW);
  L.rng=seed>8191&&seed<32768?1234:seed;
 }
 if(NOW==48)advanceYear();
 bankWeek();
}
static void nextDay(void){
 if(JOBS.loanLost){running=0;return;}
 if(mode!=MAP)stormTicks(50);
 vehicleSteps((16-H.pad)*8);animalSteps(16-H.pad);H.pad=0;herdDay();weatherDamage();
 L.day++;
 if(L.day&1)for(int i=0;i<E.fields;i++){
  u16*f=PLOT54(i).f;f[15]=clip(f[15]+1,255);f[11]=clip(f[11]-2,255);f[7]=f[15];
 }
 if(L.day<7){dailySky();if(!L.pad)flow();return;}
 streetSpawn89();
 weeklyWind91(windRows93(CLIM)[skyIndex()]);if(L.pad!=1+(L.wind>=9))flow();
 for(int i=0;i<E.fields;i++)PLOT54(i).f[6]=2*L.wet+(EXT.danger[3]?5:0);
 jobDeadline();
 L.day=0;closeWeek91();fleetWeek();
 for(int j=0;j<E.capacity;j++)if(LOT54(j))QUALITY54(j)=clip(QUALITY54(j)+4,65535);
 for(int i=0;i<E.fields;i++){
  Plot*p=&PLOT54(i);
  if(p->f[1]==3||p->f[1]==5||JOB54(i).kind)continue;
  if((PLAN54(i)&CUT72)&&PW72(PLAN54(i))<=NOW){
   int cut=PW72(PLAN54(i));editPlan(i,cut,-1);
   p->anchor=300;p->f[1]=0;p->tile=36;p->care=0;DEAL54(i)=0;
  }
  int code=schedule(N,i,NOW,PLAN54(i));
  if(code==440&&p->f[1]==4)p->f[1]=5;
  if(code>=832&&code<848){
   if(PLAN54(i)&&(PW72(PLAN54(i)))==NOW){
    p->anchor=NOW;p->rotation=code-832;editPlan(i,NOW,-1);
   }
   plant(i,code-832);
  }
 }
 for(int i=0;i<E.fields;i++)growPlot(i);
 marketTick();weeklyHazards();weeklySky();dailySky();contestWeek();
}
#ifdef HOSTCHECK
static void nextWeek(void){do{nextDay();}while(L.day);}
#endif
