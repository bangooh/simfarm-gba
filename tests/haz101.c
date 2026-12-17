#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static Save before101;
static void open101(int id){
 if(mode==MAP){action(8);action(64);action(32);action(1);}
 assert(mode==PAUSE&&drop&&tab==5);
 for(int i=0;pauseRow!=id&&i<7;i++)action(128);
 assert(pauseRow==id);
}
static void dismiss101(void){
 if(mode==PAUSE)action(8);
 if(event72)action(1);
 assert(mode==MAP&&!event72&&!pending72[N]);
}
static void refused101(int id){
 open101(id);
 before101=state;
 action(1);
 assert(mode==PAUSE&&tab==5&&drop&&pauseRow==id);
 assert(!memcmp(&state,&before101,sizeof(state)));
 assert(!event72&&!pending72[N]);
}
static void forced101(void){
 static const int eventIds[]={52,55,53,54,49,48};
 for(int id=0;id<6;id++){
  init();running=2;
  open101(id);action(1);
  assert(HAZ[id]);
  assert(mode==MAP&&running==2&&event72==eventIds[id]&&sheet==BG74_ILLUS);
  dismiss101();
  for(int j=0;j<5;j++)refused101(id);
  if(!id){refused101(1);refused101(5);}
  dismiss101();
  open101(6);action(1);assert(JOBS.disabled&&HAZ[id]);
  open101(6);action(1);assert(!JOBS.disabled&&HAZ[id]);
  dismiss101();
 }
 init();E.fields=0;refused101(1);dismiss101();
}

static void disabled101(void){
 init();running=2;
 open101(0);action(64);assert(pauseRow==6);
 action(2);assert(mode==PAUSE&&tab==5&&!drop&&!JOBS.disabled);
 action(2);assert(mode==PAUSE&&!tab&&!JOBS.disabled);
 action(2);assert(mode==MAP&&running==2&&!JOBS.disabled);
 // Compare paused and unpaused menu input with the six DOS selections.
 for(int speed=0;speed<=2;speed+=2)for(int id=0;id<6;id++){
  init();running=speed;
  assert(!manualMarks102);
  open101(6);action(1);assert(JOBS.disabled);
  open101(id);before101=state;
  action(1);assert(mode==PAUSE&&drop&&tab==5&&pauseRow==id);
  assert(!event72&&!pending72[N]&&!HAZ[id]);
  assert(JOBS.disabled==(id==1));
  assert(manualMarks102==(id==1?0u:1u<<id));
  assert(view[32*(6+id)+27] != 848+'*');
  before101.work[N].disabled=id==1;
  assert(!memcmp(&state,&before101,sizeof(state)));
  dismiss101();
  open101(id);
  if(id==1){
   refused101(id);
   open101(6);action(1);assert(!JOBS.disabled);
   open101(id);
  }
  action(1);
  assert(mode==MAP&&running==speed&&HAZ[id]&&event72&&!manualMarks102);
  dismiss101();
 }
 init();running=2;open101(6);action(1);
 action(8);assert(mode==MAP&&running==2&&JOBS.disabled);
 open101(6);action(1);assert(!JOBS.disabled);
 open101(0);action(1);assert(mode==MAP&&event72==52&&HAZ[0]);
 dismiss101();
 init();running=0;open101(3);action(1);
 assert(mode==MAP&&!running&&event72==54&&HAZ[3]);
}

static void automatic101(void){
 for(int id=0;id<4;id++){
  u16 seed102=0;
  init();open101(6);action(1);assert(JOBS.disabled);
  dismiss101();
  if(id<2){
   L.balance=id?-2:14;weeklyHazards();assert(!HAZ[2]&&!HAZ[3]);
  }else if(id==2){
   weeklyWind91(80);assert(!HAZ[0]&&!HAZ[5]);
  }else {
   NOW=26;L.day=6;
   for(int i=0;i<65536;i++){L.rng=i;if(julyRisk91()&2){seed102=i;L.rng=i;break;}}
   weatherDamage();assert(!HAZ[0]&&!HAZ[1]&&!HAZ[5]);
  }
  assert(!pending72[N]);
  open101(6);action(1);assert(!JOBS.disabled);dismiss101();
  if(id<2){weeklyHazards();assert(HAZ[id?2:3]);}
  else if(id==2){weeklyWind91(80);assert(HAZ[0]&&HAZ[5]);}
  else {L.rng=seed102;weatherDamage();assert(HAZ[1]);}
 }
}
static unsigned roll91(u16 *x){
 unsigned old=*x;return *x=(old/2)^((old%2)*0x3500u);
}
static void july91(void){
 int n[3]={0};
 init(); NOW=24;L.day=6;JOBS.disabled=1;
 before101=state;
 for(int i=0;i<65536;i++){
  u16 x=i; L.rng=i;
  unsigned expected=0;
  if(roll91(&x)%128==49)expected=32;
  else if(roll91(&x)%256==55)expected=1;
  if(roll91(&x)%64==33)expected|=2;
  unsigned actual=julyRisk91();assert(actual==expected&&L.rng==x);
  L.rng=i;weatherDamage();
  assert(L.rng==x&&!HAZ[5]&&!HAZ[0]&&!HAZ[1]&&!pending72[N]);
  n[0]+=!!(actual&32);n[1]+=actual&1;n[2]+=!!(actual&2);
 }
 before101.sim[N].rng=L.rng;
 assert(!memcmp(&before101,&state,sizeof(state)));
 printf("PASS July RNG including DISABLE for all 65536 input seeds. Wind %d tornado %d swarm %d. Counts precede eligibility.\n",n[0],n[1],n[2]);
}
static void wind91(void){
 int storms=0,twisters=0;
 for(int m=0;m<8;m++){
  init();N=m;JOBS.disabled=0;
  int boost=0,storm=0,tornado=0;
  for(int j=0;j<240;j++){
   // Same forced manual storm every year in both traces. Simulate
   // at least 1920 tornado ticks at each weekly boundary.
   if(j%48==0&&!storm){
    manualDanger91(5);storm=1;
    if(L.wind<30)boost=40-L.wind;
    storms++;
   }
   int actual=winds[m][j]+boost;
   if(boost>0)--boost;
   if(actual>=35&&!storm&&!tornado){storm=1;storms++;}
   if(actual>70&&!tornado){tornado=1;twisters++;}
   if(actual<70)tornado=0;
   if(actual<35)storm=0;
   EXT.ticks[1]=8;
   weeklyWind91(winds[m][j]);
   assert(L.wind==actual&&EXT.focus==boost&&!!HAZ[5]==storm&&!!HAZ[0]==tornado);
  }
 }
 printf("PASS 8 x 240 DOS wind entries, one manual request per year when inactive. %d storms %d tornadoes.\n",storms,twisters);
 init();HAZ[5]=28;EXT.focus=0;weeklyWind91(8);assert(L.wind==36&&EXT.focus==27&&HAZ[5]==1);
 init();L.wind=25;manualDanger91(5);assert(EXT.focus==15);
 for(int k=0;k<6;k++){L.day=k;weatherDamage();assert(EXT.focus==15);}
 weeklyWind91(20);assert(HAZ[5]&&EXT.focus==14&&L.wind==35);
 weeklyWind91(20);assert(!HAZ[5]&&EXT.focus==13&&L.wind==34);
 weeklyWind91(70-13);assert(!HAZ[0]);
 weeklyWind91(71-12);assert(HAZ[0]);
 EXT.ticks[1]=7;EXT.ticks[0]=127;weeklyWind91(19);assert(HAZ[0]);
 EXT.ticks[0]=128;weeklyWind91(19);assert(!HAZ[0]);
 puts("PASS R90 countdown migration, six daily checks, weekly thresholds and tornado age.");
}

// Check moisture entry/exit at all signed accumulator values and wind boundaries.
static void weatherBoundaries102(void){
 for(int off=0;off<2;off++)for(int i=-128;i<=127;i++){
  init();JOBS.disabled=off;L.balance=i;weeklyHazards();
  assert(!!HAZ[3]==(!off&&i>13));assert(!!HAZ[2]==(!off&&i<0));
  HAZ[2]=1;HAZ[3]=6;EXT.town[0]=0;
  weeklyHazards();assert(!!HAZ[3]==(i>=10));assert(!!HAZ[2]==(i<3));
  HAZ[3]=1;weeklyHazards();assert(!HAZ[3]);
 }
 puts("PASS flood and drought for all 256 signed moisture values with DISABLE on and off.");
}
int main(void){
 forced101();disabled101();automatic101();july91();wind91();weatherBoundaries102();
 puts("PASS 6 disaster warnings, 30 duplicate attempts, 2 conflicts, no-field locusts, 12 DOS disabled menu sequences, restore, cancel, paused clock, 4 automatic paths.");
}
