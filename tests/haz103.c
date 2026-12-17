#define HOSTCHECK
#include "main.c"
#include <stdio.h>
#include <assert.h>
static void words103(int y,const char*s){
 for(int x=1;*s;x++,s++)assert(x<29&&view[32*y+x]==(*s==' '?(y-1)*30+x:568+*s));
}
static void reports103(void){
 static const int photos[]={57,56,65,59,63,58,62,47,62,57,58};
 init();mode=MAP;startDanger(4);assert(sound==FX_WIND);pending72[N]=0;
 for(int i=0;i<11;i++){
  event72=i+48;render();assert(portrait==photos[i]);
  words103(8,events72[i+48][0]);
 }
 event72=20;render();assert(portrait==63);event72=0;
 static const char *const candidates[]={DOS_FAIR_NAME_0 DOS_FAIR_ARTICLE "HORSE" DOS_FAIR_IN,DOS_FAIR_NAME_1 DOS_FAIR_ARTICLE "COW" DOS_FAIR_IN,DOS_FAIR_NAME_2 DOS_FAIR_ARTICLE "PIG" DOS_FAIR_IN,DOS_FAIR_NAME_3 DOS_FAIR_ARTICLE "SHEEP" DOS_FAIR_IN};
 for(int i=0;i<=5;i++){
  contestType=i;contestBox=1;render();assert(portrait==74);
  if(i==4)words103(8,events72[61][0]);
  else words103(8,DOS_FAIR_TITLE);
  if(i<4)words103(10,candidates[i]);
  if(i>4)continue;
  for(int result=0;result<=1;result++){
   JOBS.pad=128|(i<<4)|4;LOCAL.stream=result?(i==4?512:256):0;
   u16 seed=LOCAL.stream,rng=L.rng;advance89(&seed);int cash=F.cash;
   contestWeek();render();
   assert(rng==L.rng&&seed==LOCAL.stream&&F.cash==cash+1000*result);
   assert(contestBox==3-result&&portrait==(i==4?76-result:result?70+i:74));
   if(i==4)words103(9,result?DOS_RODEO_WON_2:DOS_RODEO_LOST_2);
   else words103(9,result?DOS_FAIR_WON_2:DOS_FAIR_LOST_2);
  }
 }
}
static void swarm103(int speed){
 init();mode=MAP;running=speed;startDanger(1);
 int x=FIELD54(0)[0],y=FIELD54(0)[1];
 PLOT54(0).f[1]=1;PLOT54(0).tile=840;PLOT54(0).f[12]=0;
 for(int j=0;j<8;j++)BARE54(0)[j]=0;
 strike(x+1,y+2,256);assert(!PLOT54(0).f[12]);
 PLOT54(0).tile=839;EXT.fx=x;EXT.fy=y;EXT.x=x+2;EXT.y=y+2;
 int step=speed==4?2:speed==3?3:5;
 u16 seed=LOCAL.stream=0x72a1,rng=L.rng,herd=H.random;
 int dx=(advance89(&seed)&1)?1:-1,dy=(advance89(&seed)&1)?1:-1;
 stormTicks(4*step-1);assert(!PLOT54(0).f[12]);
 stormTicks(1);assert(PLOT54(0).f[12]==1024&&BARE54(0)[4]==24&&BARE54(0)[3]==12);
 assert(EXT.x==x+2+dx&&EXT.y==y+2+dy&&LOCAL.stream==seed&&L.rng==rng&&H.random==herd);
 int end=(512/step+1)*step;
 stormTicks(end-1-4*step);assert(HAZ[1]);
 stormTicks(1);assert(!HAZ[1]&&stormClock()==end);
 PLOT54(0).f[12]=65530;strike(x+7,y+7,256);assert(PLOT54(0).f[12]==65535);
}
static void tornado103(void){
 init();mode=MAP;running=2;startDanger(0);L.wind=1;
 EXT.ticks[0]=127;EXT.ticks[1]=7;EXT.phase=19;EXT.x=1;EXT.y=30;EXT.dx=0;EXT.dy=1;
 u16 seed=LOCAL.stream=0x0604,rng=L.rng;assert((advance89(&seed)&15)==6);
 int dx=advance89(&seed)&1,dy=advance89(&seed)&1;
 if(advance89(&seed)&1)dx=-dx;
 if(advance89(&seed)&1)dy=-dy;
 stormTicks(1);assert(HAZ[0]&&stormClock()==1920&&!EXT.x);
 assert(LOCAL.stream==seed&&L.rng==rng&&EXT.dx==1+dx&&EXT.dy==1+dy);
 weeklyWind91(1);assert(!HAZ[0]);
}
int main(void){
 reports103();for(int speed=1;speed<=4;speed++)swarm103(speed);tornado103();
 puts("PASS DOS portraits (12 reports, all fair/rodeo prompts and results), winner RNG, 4-speed swarm strikes and expiry, 680..839 crop limit, tornado steering and weekly clearance.");
}
