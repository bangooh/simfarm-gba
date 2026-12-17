// Independent traffic-only DOS reference. Run via python3 sim102traffic.py.
#define HOSTCHECK
#include "main.c"
#include <stdio.h>
#include <assert.h>
#include <string.h>
static u8 counts[28],ranges[3][2],scenario[9216][5],roadClass[9216],exits91[9216];
static unsigned seed91,checks,clamps,denied91,spawned;
static int random91(void){
 for(int j=0;j<8;j++){
  unsigned feedback=!!(seed91&2)^!!(seed91&4);
  seed91=(seed91>>1)+(feedback<<15);
 }
 return seed91;
}
static int get91(void){int v=getchar();assert(v>=0);return v;}
static int word91(void){int a=get91();return a+256*get91();}
static const int dd[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
static void dosTurn91(StreetCar *car){
 // D61A-D7F3, doubled heading and retry counter.
 int prev=car->dir,trial=prev,fail=0;
 do{
  unsigned mask=exits91[car->x*96+car->y];
  if(counts[mask]>1)mask&=~counts[24+prev/2];
  if((random91()&1)&&counts[mask]){
   int choice=random91()&3;
   while(!(mask&counts[16+choice]))choice=(choice+1)%4;
   prev=trial=2*choice;
  }
  int x=car->x+dd[trial/2][0],y=car->y+dd[trial/2][1];
  x=x<0?0:x>95?95:x;y=y<0?0:y>95?95:y;
  int p=x*96+y;
  if(roadClass[p]==2&&(scenario[p][3]&8))denied91++;
  else if(roadClass[p]){
   clamps+=car->x==x&&car->y==y;
   car->x=x;car->y=y;car->dir=trial;return;
  }
  trial=(trial+2)%8;
 }while(trial!=prev&&++fail<=4);
 car->type=0;
}
int main(void){
 assert(fread(counts,1,28,stdin)==28&&fread(ranges,1,6,stdin)==6);
 init();
 for(N=0;N<8;N++){
  StreetCar ref[16]={0};
  LOCAL.stream=seed91=word91();int cx=get91(),cy=get91();
  for(int i=0;i<16;i++){
   int f=word91(),x=word91(),y=word91(),d=get91(),t=get91();
   if(f&1)ref[i]=(StreetCar){x,y,d,t+1};
  }
  assert(!memcmp(LOCAL.cars,ref,sizeof(ref)));
  assert(fread(scenario,1,sizeof(scenario),stdin)==sizeof(scenario));
  memset(roadClass,0,sizeof(roadClass));memset(exits91,0,sizeof(exits91));
  for(int p=0;p<9216;p++){
   int tile=scenario[p][0]+256*(scenario[p][1]&7);
   for(int k=0;k<3;k++)if((unsigned)(tile-ranges[k][0])<ranges[k][1])roadClass[p]=k+1;
  }
  prepareNav();
  for(int p=0;p<9216;p++){
   for(int d=0;d<4;d++){
    int x=p/96+dd[d][0],y=p%96+dd[d][1];
    if((unsigned)x<96&&(unsigned)y<96&&roadClass[x*96+y])exits91[p]|=1<<d;
   }
   assert(exitsAt(p/96,p%96)==exits91[p]);
   assert(streetExits104(p/96,p%96)==exits91[p]);
   assert(carRoad91(p/96,p%96,streetTile(p/96,p%96))==(roadClass[p]&&!(roadClass[p]==2&&(scenario[p][3]&8))));
  }
  for(int w=0;w<480;w++){
   for(int i=0;i<16;i++)if(!ref[i].type){ref[i]=(StreetCar){cx,cy,0,1+(random91()&3)};spawned++;break;}
   streetSpawn89();
   for(int t=0;t<112;t++){
    for(int i=0;i<16;i++)if(ref[i].type){dosTurn91(&ref[i]);checks++;}
    mode=(t&1)?ATLAS:MAP; // cached and direct road exits share DOS movement rules
    streetStep();
    if(seed91!=LOCAL.stream||memcmp(LOCAL.cars,ref,sizeof(ref))){
     fprintf(stderr,"traffic divergence: scenario %d week %d step %d\n",N,w,t);return 1;
    }
   }
  }
  printf("SCEN%u 53760 ticks match, end seed %04x\n",N,seed91);
 }
 assert(getchar()==EOF&&denied91&&clamps&&spawned);
 printf("PASS 73728 tile tests, 430080 traffic ticks, %u vehicle decisions, %u spawned, %u edge holds, %u private-road denials\n",checks,spawned,clamps,denied91);
}
