// SCEN0, game paused: verify the original mouse actions through the GBA keys.
// DOS SCHEDULE 0x2E191 checks the current week, status 4 and no active deal.
// 0x2E238 and 0x2E664 write a new sequence from the selected future week.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include "schedule_keys107.h"
#include <stdio.h>

static void open103(void){
 init();assert(mode==MAP&&hitField()==I);
 action(1);action(128);assert(mode==FIELD&&NOW==week&&NOW==29&&!PLAN&&!DEAL);
}
static void tool103(int index){
 assert(!actions72);
 focus107(index);
 action(1);assert(armed111==index);action(128);if(index==4)action(1);
}
static void contract103(void){
 for(int state103=0;state103<10;state103++){
  open103();DATA[1]=state103;
  int s=CROP,price=L.market[s],n=contracts(s);
  u32 money=F.cash;
  tool103(5);assert(actions72==CONTRACT101);
  action(1);
  assert(DEAL==(state103==4?price:0));
  assert(contracts(s)==n+(state103==4)&&F.cash==money);
  if(state103!=4)continue;
  assert(codeAt(NOW)==198);
  L.market[s]+=10;tool103(5);action(1);
  assert(DEAL==price&&contracts(s)==n+1);
 }
 for(int dir=0;dir<2;dir++){
  open103();action(dir?256:512);tool103(5);
  assert(actions72==CONTRACT101&&!DEAL);action(2);
  if(!dir){action(1);assert(!actions72&&!PLAN);}
 }
 open103();tool103(5);DATA[1]=5;action(1);assert(!DEAL);
 open103();tool103(5);NOW++;action(1);assert(!DEAL);
}
static void overwrite103(void){
 open103();int start=NOW;
 int before[12];for(int j=0;j<12;j++)before[j]=codeAt(start+j);
 // Book a later crop, then replace the calendar from an earlier week.
 action(256);action(256);action(1);action(16);action(1);
 assert(PW72(PLAN)==start+8);
 action(512);action(1);action(128);action(1);
 assert(PW72(PLAN)==start+4&&!LATER(I)[0]);
 for(int j=0;j<4;j++)assert(codeAt(start+j)==before[j]);
 assert(codeAt(start+4)==832+pick);
 // A subsequent booking must keep the prefix, and B must be a no-op.
 int first=PLAN;
 action(256);action(1);action(1);
 assert(PLAN==first&&PW72(LATER(I)[0])==start+8);
 int second=LATER(I)[0];
 action(512);action(1);action(128);action(2);
 assert(PLAN==first&&LATER(I)[0]==second);
 action(16);tool103(4);
 assert(PLAN==first&&LATER(I)[0]==(((start+5)<<4)|CUT72)&&!LATER(I)[1]);
 for(int t=start+5;t<240;t++)assert(codeAt(t)==209);
}
static void cutContract103(void){
 open103();int before[6];for(int j=0;j<6;j++)before[j]=codeAt(NOW+j);
 tool103(5);action(1);
 int price=DEAL;assert(price>0);
 action(16);action(256);tool103(4);
 assert(!actions72&&DEAL==price&&codeAt(NOW)==198);
 for(int i=1;i<5;i++)assert(codeAt(NOW+i)==before[i]);
 for(int i=NOW+5;i<240;i++)assert(codeAt(i)==209);
 // CUT is reversible by scheduling a crop on that same future week.
 action(1);action(16);action(1);
 assert(codeAt(NOW+5)==832+pick&&DEAL==price);
}
int main(void){
 contract103();overwrite103();cutContract103();
 puts("DOS SCHEDULE: current-only contract, duplicate lock, stale status, prefix retention, overwrite and CUT under contract OK");
 return 0;
}
