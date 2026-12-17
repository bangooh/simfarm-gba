// Host-only checks for the English DOS job dispatcher and end-of-week rules.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include "schedule_keys107.h"
#include <stdio.h>

static void noEquipment103(void){
 init();N=0;E.fields=2;E.stores=0;yardCount102=0;
 L.lease=0;L.buy=1;F.cash=10000;
 for(int k=fleetOffset[N];k<fleetOffset[N+1];k++)state.wear[k]=192;
 for(int i=0;i<2;i++){
  JOB54(i)=(Job){0};PLOT54(i).f[1]=4;PLOT54(i).care=0;
 }
}
static void select103(int menu,int k){
 if(menu){
  action(1);assert(mode==FIELD);action(128);focus107(6+k);
  assert(cmd72==6+k);action(1);action(128);action(1);
 }else{
  action(2);assert(mode==EDITBAR);
  for(int i=0;i<7;i++)action(128);
  action(1);assert(mode==CHOICE);
  for(int i=0;i<k;i++)action(128);
  action(1);assert(target&&popupPick==k);action(1);assert(!target);
 }
}
// 0x26D50..0x26F6D: manual orders consume one unit before reserving a tractor.
static void manual103(void){
 for(int menu=0;menu<2;menu++)for(int k=0;k<4;k++)for(int source=0;source<4;source++){
  init();assert(hitField()==I&&DATA[1]==4);
  int field=I,id=21+k;
  L.consumed[id]=stock[N][id][0];F.bought[id]=source==2;
  L.buy=source!=0;F.cash=source==1?274:10000;
  u32 cash=F.cash;
  DATA[7]=DATA[15]=10;DATA[11]=21;
  for(int h=0;h<3;h++){DATA[8+h]=101;BED.roll[h]=60;}
  select103(menu,k);
  assert(I==field&&DATA[1]==4&&DATA[11]==21&&DATA[15]==10);
  if(source<2){
   assert(!BED.care&&!JOB54(I).kind&&F.cash==cash);
   assert(!requestCare103(I,k+1));jobDeadline();
   assert(DATA[15]==10&&DATA[11]==21&&F.cash==cash);
   continue;
  }
  cash-=source==3?275:0;
  assert(BED.care==k+1&&JOB54(I).paid&&F.cash==cash&&Q(id)==0);
  assert(!requestCare103(I,1+(k+1)%4)&&F.cash==cash);
  for(int i=0;i<2;i++)jobDeadline();
  assert(!BED.care&&!JOB54(I).kind&&BED.last==8&&DATA[1]==4&&F.cash==cash);
  assert(DATA[15]==(k?10:255)&&DATA[11]==(k?53:21));
  for(int h=0;h<3;h++)assert(DATA[8+h]==(k==h+1?0:101)&&BED.roll[h]==(k==h+1?15:60));
 }
}
// The field loop at 0x17D49 advances each field one substage per pass.
// The per-field deadline at 0x2F19A handles even a missing plow or tractor.
static void order103(int batch){
 noEquipment103();state.wear[0]=0;
 PLOT54(0).f[1]=3;assert(!requestCare103(0,2));
 PLOT54(1).f[11]=10;assert(requestCare103(1,2));
 u32 paid=F.cash;
 for(int n=0;n<32;n+=batch)dispatch(batch);
 assert(!JOB54(0).lead.ref&&JOB54(1).lead.ref==1&&!JOB54(1).tool.ref);
 assert(!L.planted&&PLOT54(1).f[11]==10&&F.cash==paid);
 jobDeadline();jobDeadline();
 assert(F.cash==paid&&PLOT54(1).f[11]==42&&PLOT54(0).f[1]==4&&L.planted==1);
 assert(!JOB54(0).kind&&!JOB54(1).kind&&!assigned(1));
}
static void planting103(void){
 noEquipment103();L.lease=1;F.cash=999999;
 PLOT54(0).f[1]=3;
 dispatch(1);assert(!JOB54(0).lead.ref);
 dispatch(1);assert(JOB54(0).lead.ref&&!JOB54(0).tool.ref);
 dispatch(1);assert(JOB54(0).stage==1&&JOB54(0).tool.ref);
 Job*j=&JOB54(0);
 int seen=0;
 for(int i=0;i<896&&j->kind;i++){
  if(j->stage==7){assert(!j->paid&&j->tool.ref);seen|=1;}
  if(j->stage==1&&j->paid){assert(j->tool.ref);seen|=2;}
  if(j->stage==6&&j->tool.ref){assert(L.planted==1);seen|=4;}
  dispatch(1);
 }
 assert(seen==7&&!j->kind&&L.planted==1);
 jobDeadline();assert(L.planted==1);
}
static void completed103(void){
 noEquipment103();L.lease=1;F.cash=999999;
 PLOT54(0).f[1]=0;PLOT54(0).f[11]=7;
 L.consumed[22]=stock[N][22][0];F.bought[22]=1;
 assert(requestCare103(0,2)&&!Q(22));
 dispatch(896);assert(!JOB54(0).kind&&!PLOT54(0).care&&PLOT54(0).f[11]==39);
 assert(!PLOT54(0).f[1]&&F.cash==999999u-P(0)/2-P(3)/2);
 jobDeadline();assert(PLOT54(0).f[11]==39);
}
static void wear103(void){
 noEquipment103();
 int x=0,y=0;
 for(int p=96;p<96*96;p++){
  int t=workTile(p/96,p%96);
  if(t>=15&&t<=30){x=p/96;y=p%96;break;}
 }
 assert(x);
 Job*j=&JOB54(0);
 *j=(Job){.kind=4,.stage=2,.lead={1,x-1,y,2,0},.tool={7,x-1,y,2,0}};
 state.wear[0]=state.wear[6]=state.usage[0]=state.usage[6]=0;
 state.offroad[N]=10;haul(&j->lead,x,y);
 assert(!state.offroad[N]&&state.wear[0]==2&&state.wear[6]==2);
 j->stage=1;j->lead.x=x-1;state.offroad[N]=10;haul(&j->lead,x,y);
 assert(state.wear[0]==4&&state.wear[6]==2);
}
int main(void){
 manual103();order103(1);order103(8);order103(32);planting103();completed103();wear103();
 puts("R103: 32 manual treatment inputs, single and batched reservations, planting, equipment cleanup and shared wear OK");
 return 0;
}
