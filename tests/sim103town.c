// Host-only comparison. This uses stock SSM weather rows, controlled wind
// and fiscal inputs, without hazards, auctions or unrelated RNG consumers.
#define HOSTCHECK
#include "main.c"
#include <stdio.h>
#include <assert.h>
#include <string.h>
static int read16(void){
 int l=getchar(),h=getchar();assert(l>=0&&h>=0);return l+h*256;
}
static int tick103;
static void check103(u16 got,const char *what){
 int expect=read16();
 if(got!=expect)fprintf(stderr,"Scenario %d step %d: %s %u expected %d\n",N,tick103,what,got,expect);
 assert(got==expect);
}
#define EXPECT(x) check103((x),#x)
static void weather103(void){
 init();
 for(N=0;N<8;N++){
  NOW=L.profile=L.balance=0;H.landWet=L.wet=8;
  L.skySeed=defaults[N][3];newSky(&L,N);
  for(tick103=0;tick103<480;tick103++){
   EXPECT(L.skySeed);L.wind=windRows93(CLIM)[skyIndex()];EXPECT(L.wind);EXPECT(temperature(NOW));
   for(int d=0;d<7;d++){
    int sky=skyDay(d);if(sky==3&&temperature(NOW)<=32)sky=4;
    EXPECT(sky);
   }
   for(L.day=0;L.day<7;L.day++){dailySky();EXPECT(L.balance);}
   if(++NOW>=48){NOW=0;L.profile=(L.profile+1)%5;}
   weeklySky();EXPECT(H.landWet);EXPECT(L.balance);
  }
 }
 puts("PASS 26880 daily skies and water balances, 3840 weekly seed and land moisture states over eight SSM climate traces.");
}
static void fiscal103(void){
 int reserve=read16(),pot=read16(),rate=read16();
 Setup93 s={0};initialRegion93(&s);assert(previewWorld93(&s,0x1234));startFarm93(&s,-1);
 assert(EXT.carry==(u32)reserve&&EXT.pot==(u32)pot);
 int base=TOWNBASE;
 EXT.pot=100000;EXT.carry=0;
 for(int j=0;j<144;j++)if(!owner(j))JOBS.zone[j]=209;
 unsigned levels=0;
 for(int j=0;j<144;j++)if(owner(j)==2)levels+=townByte(j)>>4;
 assert(levels*rate>65535);annualTown(0);
 assert(EXT.pot==100000-(u16)(levels*rate));
 JOBS.zone[base]=6;JOBS.assigned=1+base;EXT.pot=25;
 develop();assert(!EXT.pot&&townByte(base)==5);
 EXT.pot=-15;develop();assert(!EXT.pot&&townByte(base)==5);
 init();N=1;EXTRA.fresh=1;EXTRA.hub0=65;
 JOBS.zone[65]=161;JOBS.zone[90]=1;JOBS.zone[77]=161;JOBS.zone[92]=177;
 JOBS.assigned=91;EXT.town[1]=1;EXT.pot=-200;
 develop();assert(owner(90)==0&&townIndex()==92);
 printf("PASS designed farm reserve %d and budget %d, 16-bit annual maintenance, airport at level 0, reassignment after abandonment.\n",reserve,pot);
 int votes=0,decreases=0;
 init();
 for(N=0;N<8;N++)for(tick103=0;tick103<480;tick103++){
  int n=tick103/48%5;
  if(!(tick103%48))EXT.pot+=(int[]){-6500,16000,8000,4000,30000}[n];
  int old=townLevel();develop();decreases+=townLevel()<old;
  if(tick103%48==47){
   int tax=(int[]){14000,52000,9000,14000,84000}[n];EXT.pot+=tax;annualTown(tax);
  }
  int vote=!!JOBS.vote;
  if(vote){JOBS.vote=3;townKey(1,0);votes++;}
  EXPECT(townIndex());EXPECT(townByte(townIndex()));
  EXPECT(EXT.pot);EXPECT(EXT.pot>>16);EXPECT(EXT.carry);EXPECT(EXT.carry>>16);
  EXPECT(vote);
 }
 assert(votes&&decreases);
 printf("PASS 3840 weekly town steps, 80 annual budgets, %d airport votes, %d level decreases (controlled inflows).\n",votes,decreases);
}
static void resources103(void){
 int food[4],water[4];
 for(int s=0;s<4;s++){food[s]=read16();water[s]=read16();}
 int cold=read16(),hot=read16(),damage=read16(),cap=read16();
 init();N=0;
 for(int m=0;m<8;m++)if(temps[m][0]<=cold-1){N=m;break;}
 NOW=L.day=L.profile=0;H.siteN=0;H.size=1;
 assert(temperature(0)<=cold-1);
 for(int sp=0;sp<4;sp++)for(int stall=0;stall<=1;stall++){
  for(int t=cold-1;t<=hot+1;t++)for(int level=0;level<=255;level++){
   EXTRA.temp=t-temperature(0);
   Animal*a=&AN(0);*a=(Animal){.sp=sp,.food=level,.drink=255-level,.health=level,.flags=stall?4:0};
   herdDay();
   int h=level-(!stall&&(t<cold||t>hot)?damage:0);
   assert(a->health==(h<0?0:h));
   assert(a->food==(level>255-food[sp]?255:level+food[sp]));
   assert(a->drink==(level<water[sp]?255:255-level+water[sp]));
  }
 }
 memset(&H,0,sizeof(H));L.day=6;
 H.siteN=2;H.sites[0][0]=H.sites[1][0]=16;
 H.feeders[0].x=1;H.order[0]=2;H.order[1]=1;
 for(int a=0;a<=255;a++)for(int b=0;b<=255;b++){
  H.feeders[0].qty=0;H.level[1]=a;H.level[0]=b;
  towerDay();
  assert(!H.level[1]&&H.level[0]==(a>=cap?b:0));
  assert(H.feeders[0].qty==2*(a+b>=cap?cap:a+b));
 }
 printf("PASS %d animal feed, thirst and exposure cases, 65536 two-tower withdrawals with no inflow.\n",8*(hot-cold+3)*256);
}
int main(void){
 weather103();fiscal103();resources103();assert(getchar()==EOF);return 0;
}
