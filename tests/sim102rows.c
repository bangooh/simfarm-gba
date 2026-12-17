#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
static int get102(void){
 int a=getchar(),b=getchar(); assert(a>=0&&b>=0);return a+b*256;
}
static void check102(int v){static int index;int expected=get102();index++;if(v!=expected)fprintf(stderr,"SCEN%d index %d expected %d got %d\n",N,index,expected,v);assert(v==expected);}
static void event102(void){
 for(int id=0;id<2;id++)for(int rng=1;rng<=32;rng++){
  init();JOBS.zone[2]=5;NOW=id?36:24;L.rng=rng;
  u32 cash=F.cash, income=L.income,misc=BOOK81.misc;
  contestWeek();assert(contestBox==1);contestKey(1);
  int cost=id?200:500;assert(F.cash==cash-cost&&BOOK81.misc==misc+cost);
  for(int n=0;n<(id?3:2);n++)contestWeek();
  assert(contestBox==2||contestBox==3);assert(F.cash==cash-cost+(contestBox==2?1000:0));
  assert(L.income==income&&BOOK81.misc==misc+cost);
 }
}
int main(void){
 init();
 for(int i=0;i<4;i++){check102(lifeWeeks[i]);check102(adultWeeks[i]);check102(gestation[i]);check102(foodStep[i]);check102(drinkStep[i]);check102(drinkLimit[i]);check102(foodLimit[i]);}
 int farms=0,herds=0,sites=0,fields=0;
 for(N=0;N<8;N++){
  check102(E.fields);fields+=E.fields;
  for(int j=0;j<E.fields;j++)for(int t=0;t<240;t++)check102(schedule(N,j,t,0));
  check102(H.size);herds+=H.size;
  for(int j=0;j<H.size;j++){
   Animal a=AN(j);
   int cells[]={a.age,a.x,a.y,a.sp,a.h,a.walk,a.food,a.drink,a.health,a.flags,a.preg};
   for(int k=0;k<11;k++)check102(cells[k]);
  }
  check102(H.siteN);sites+=H.siteN;
  for(int j=0;j<H.siteN;j++){
   for(int k=0;k<3;k++)check102(H.sites[j][k]);
   if(H.sites[j][0]==16)check102(H.level[j]);
  }
  farms++;
 }
 assert(getchar()==EOF);
 printf("DOS initial records OK. %d farms, %d fields x 240 weeks = %d entries, %d animals x 11 values, 28 livestock parameters, %d water structures.\n",farms,fields,fields*240,herds,sites);
 event102();puts("GBA July & October event fees, prize and ledger treatment over 64 seeded cases OK.");
 init();N=3;int j=0;while(j<96&&H.feeders[j].ytype>=128)j++;assert(j<96);H.feeders[j].qty=0;L.day=6;towerDay();assert(H.feeders[j].qty==128);
 init();N=2;addAnimal(30,30,0);Animal*a=&AN(0);
 a->age=193;a->flags=2;NOW=3;L.day=6;herdDay();assert(a->flags&1);
 a->preg=48;NOW=4;herdDay();assert(H.size==2&&H.births==1);
 a->age=960;herdDay();assert(H.size==1&&H.lost==1);
 puts("GBA tower refill, conception, birth and lifespan OK");
}
