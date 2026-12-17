#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void checkTown89(void){
 init();N=1;
 EXT.carry=40000;EXT.pot=50000;annualTown(3000);
 int p=townIndex();
 assert(JOBS.vote&&JOBS.zone[p]==254&&!groundAllowed75());
 JOBS.vote=4;townKey(1,0);
 assert(JOBS.vote==4&&JOBS.zone[p]==254);
 townRandom75=6;timeout75();
 assert(!JOBS.vote&&!owner(p)&&townIndex()==TOWNBASE);
 annualTown(3000);assert(JOBS.vote&&townIndex()==p);
 JOBS.vote=3;townKey(1,0);
 assert(!JOBS.vote&&townLevel()==10&&(townByte(p)&15)==5);
 develop();assert(townLevel()==11);
 EXT.pot=(u32)-25;develop();assert(townLevel()==10&&!EXT.pot);
 // One park and sixteen built lots fail the strict inequality.
 EXTRA.fresh=1;memset(JOBS.zone,0,sizeof(JOBS.zone));
 for(int j=0;j<16;j++)JOBS.zone[j]=j?7:5;
 JOBS.zone[16]=254;assert(!groundAllowed75());
 JOBS.zone[17]=7;assert(groundAllowed75());
 puts("Town vote, rejected timeout, release, airport, growth, decline and park limit OK");
}
// Fixed starting capital keeps the time comparison independent of insolvency.
// Process daily ticks directly, accepting the first vote and declining events.
static unsigned replay102(int map,int pass){
 Setup93 setup={0};selectCell93(&setup,regionGridXY93[map][0],regionGridXY93[map][1]);
 startFarm93(&setup,map);assert(N==map&&mode==MAP);
 int w0=NOW,d0=L.day,votes=0,flash=0;
 F.cash=5000000;
 for(int d=0;d<480*7;d++){
  if(JOBS.vote){JOBS.vote=1;townKey(1,0);votes++;}
  if(contestBox)contestKey(2);
  event72=EXTRA.notice=houseNotice=0;
  nextDay();assert(!JOBS.loanLost);
  assert(L.day==(d0+d+1)%7&&NOW==(w0+(d0+d+1)/7)%48);
  if(!L.day){assert(validLocal(&state)&&validPasture(&H,&EXTRA,&state.more[N]));flash++;}
 }
 assert(flash==480&&L.years==10);
 seal();assert(valid(&state));
 unsigned crc=digest(&state);
 if(!pass)printf("SCEN%d 480 weeks, cash %u, planted %u, harvested %u, failed %u, livestock %u, births %u, lost %u, votes %d, crc %08x\n",map,F.cash,L.planted,L.picked,L.failed,H.size,H.births,H.lost,votes,crc);
 return crc;
}
int main(void){
 setbuf(stdout, NULL);checkTown89();
 for(int n=0;n<8;n++){
  unsigned sum=replay102(n,0);
  assert(sum==replay102(n,1));
 }
 puts("PASS GBA repeatability only, 8 scenarios x 480 weeks x 2, 53760 daily advances. No DOS end-state comparison.");
}
