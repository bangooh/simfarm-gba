// Compare live movement with the three DOS choices. No generated vehicle
// paths or route cache are used by the reference, only the ground tile.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int x,y,gx,gy,hx[3],hy[3],moves; } Track102;
static int checks102,histChanges102,closed102,tows102;
static void begin102(Track102*t,Rig*r,int x,int y,int gx,int gy){
 *t=(Track102){x,y,gx,gy,{x,x,x},{y,y,y},0};
 *r=(Rig){LEASE_ID,x,y,4,0};
}
// File offsets in the English DOS executable. 0xFBA2 chooses Y on ties,
// 0xFC14 scores forward and both perpendiculars, 0xFEFA exempts the goal.
static int choice102(Track102*t,int history){
 int dx=t->gx-t->x,dy=t->gy-t->y,horizontal=abs(dx)>abs(dy);
 int ax[3]={horizontal?(dx<0?-1:1):0,horizontal?0:-1,horizontal?0:1};
 int ay[3]={horizontal?0:(dy<0?-1:1),horizontal?-1:0,horizontal?1:0};
 int best=1883,answer=-1;
 for(int k=0;k<3;k++){
  int x=t->x+ax[k],y=t->y+ay[k],a=t->gx-x,b=t->gy-y;
  if((unsigned)x>=96||(unsigned)y>=96)continue;
  int score=k?5:0;
  if(a*a+b*b>4){
   int tile=workTile(x,y);
   if(15<=tile&&tile<=31)score+=85;
   else if(!((150<=tile&&tile<=172)||(188<=tile&&tile<=192)))continue;
   if(history)for(int i=0;i<3;i++)if(t->hx[i]==x&&t->hy[i]==y){score+=200;break;}
  }
  if(score<best){best=score;answer=x*96+y;}
 }
 return answer;
}
static void verify102(Track102*t,Rig*r){
 if(t->x==t->gx&&t->y==t->gy){
  assert(haul(r,t->gx,t->gy)&&!r->age);return;
 }
 int p=choice102(t,1);histChanges102+=p!=choice102(t,0);
 for(int k=2;k>0;k--){t->hx[k]=t->hx[k-1];t->hy[k]=t->hy[k-1];}
 t->hx[0]=t->x;t->hy[0]=t->y;
 int goal=t->gx*96+t->gy;
 if(p<0){closed102++;p=goal;}
 if(++t->moves==64&&p!=goal){tows102++;p=goal;}
 assert(!haul(r,t->gx,t->gy));
 assert(p==96*r->x+r->y);assert((r->age==0)==(p==goal));
 t->x=p/96;t->y=p%96;checks102++;
}
static void compare102(void){
 for(int m=0;m<8;m++){
  init();N=m;
  for(int seed=0;seed<80;seed++){
   Job*j=&JOB54(seed%E.fields);*j=(Job){.kind=5,.stage=2};
   Track102 a,b;
   begin102(&a,&j->lead,8+seed,12+seed*13%71,92-seed,51);
   begin102(&b,&j->truck,89-seed,5+seed*19%86,seed,34);
   for(int i=0;i<64;i++){verify102(&a,&j->lead);verify102(&b,&j->truck);}
   assert(!j->tool.age);*j=(Job){0};
  }
 }
 assert(histChanges102&&closed102&&tows102);
 printf("DOS steering: 1280 paired lead/truck routes, %d steps, %d history-sensitive, %d blocked and %d at limit.\n",checks102,histChanges102,closed102,tows102);
}
static void cross102(int longTrip){
 init();H.size=0;E.fields=48;E.pad=1;E.stores=0;
 memset(JOBS.zone,0,sizeof JOBS.zone);
 memset(state.works[N],0xaa,sizeof state.works[N]);
 memset(CUT,255,sizeof CUT);H.links=0;
 Track102 route[96];
 int a=longTrip?5:18,b=longTrip?82:69,d=longTrip?90:69;
 int before=tows102;
 for(int k=0;k<48;k++){
  int n=32+k%24;
  Job*j=&JOB54(k);*j=(Job){.kind=5,.stage=2};
  begin102(route+2*k,&j->lead,k<24?a:n,k<24?n:a,k<24?b:n,k<24?n:d);
  begin102(route+2*k+1,&j->truck,k<24?b:n,k<24?n:d,k<24?a+1:n,k<24?n:a+1);
 }
 for(int s=0;s<64;s++)for(int k=0;k<48;k++){
  verify102(route+2*k,&JOB54(k).lead);
  verify102(route+2*k+1,&JOB54(k).truck);
 }
 for(int k=0;k<96;k++){
  Track102*t=route+k;assert(t->x==t->gx&&t->y==t->gy);
 }
 assert(tows102-before==(longTrip?96:0));
}
static void harvest102(void){
 // DOS 0x2E978 separates combine substages 2 and 3 by truck reservation.
 // Hand harvest has its own 10..15 range and charges only once at 0x16204.
 for(int test=0;test<3;test++){
  init();N=0;F.cash=50000;E.fields=1;E.stores=E.capacity=0;L.lease=0;
  int hand=test==2,truck=test==1;
  for(int k=fleetOffset[N];k<fleetOffset[N+1];k++)state.wear[k]=192;
  yardCount102=0;
  Plot*p=&PLOT54(0);p->crop=0;G(0)=hand?1:0;L.market[0]=100;DEAL54(0)=0;
  assert(param[G(0)][7]==hand);
  p->f[1]=5;p->f[3]=param[G(0)][0];p->f[4]=p->f[12]=0;
  Job*j=&JOB54(0);*j=(Job){0};
  if(!hand){
   j->lead=(Rig){LEASE_ID,14,20,4,0};j->tool=(Rig){LEASE_ID,22,20,4,0};
  }
  if(truck)L.lease=1;
  runJob(0);
  if(truck)assert(j->stage==1&&j->truck.ref&&j->lead.x!=j->tool.x);
  else{
   for(int i=0;i<64;i++)runJob(0);
   if(!hand)assert(j->lead.x==j->tool.x-1&&j->lead.y==j->tool.y);
   assert(!j->stage&&!j->truck.ref&&F.cash==(hand?49500u:50000u));
  }
  assert(!L.picked&&!L.failed&&p->f[1]==5);
  u32 before=F.cash;
  jobDeadline();
  if(!hand&&!truck)assert(!L.picked&&L.failed==1&&F.cash==before&&p->last==5);
  else assert(L.picked==1&&!L.failed&&F.cash>before&&p->last==2);
  u32 after=F.cash;
  jobDeadline();
  assert(!j->kind&&!j->lead.ref&&!j->tool.ref&&!j->truck.ref&&F.cash==after&&L.failed+L.picked==1);
 }
}
static void weekly102(void){
 int count=0,credit=0,failed=0,waiting=0;
 for(int m=0;m<8;m++)for(int lease=0;lease<=1;lease++)for(int kind=3;kind<=5;kind+=2){
  init();N=m;F.cash=9000000;L.lease=lease;L.buy=1;
  for(int i=0;i<E.fields;i++){
   Plot*p=&PLOT54(i);p->care=0;
   if(kind==3)plant(i,p->crop);
   else{p->f[1]=5;p->f[3]=param[G(p->crop)][0];p->f[4]=p->f[12]=0;}
  }
  assert(valid(&state));
  for(int step=0;step<112;step++)vehicleSteps(8);
  count+=E.fields;credit+=L.planted+L.picked;
  for(int i=0;i<E.fields;i++){
   assert(!JOB54(i).stage);
   if(lease)assert(!JOB54(i).kind);
   waiting+=!!JOB54(i).kind;
  }
  jobDeadline();int after=L.planted+L.picked;failed+=L.failed;
  assert(after+L.failed==E.fields&&valid(&state));jobDeadline();
  assert(L.planted+L.picked==(u32)after&&after+L.failed==E.fields);
  for(int i=0;i<E.fields;i++)assert(!JOB54(i).kind&&!JOB54(i).tool.ref&&!JOB54(i).lead.ref&&!JOB54(i).truck.ref);
 }
 printf("96 simultaneous movers in two crossings. %d field jobs, %d complete, %d waiting for equipment, %d failed, no duplicate credit.\n",count,credit,waiting,failed);
}
// Save during a leg so restored turns remain deterministic for both rigs.
static void resume102(void){
 memset(flash84,255,sizeof flash84);memset(checked85,0,sizeof checked85);
 init();baseline93();
 memset(state.works[N],0xaa,sizeof state.works[N]);memset(CUT,255,sizeof CUT);
 E.pad=1;H.links=0;
 Job*j=&JOB54(0);*j=(Job){.kind=5,.stage=2};
 Track102 a,b;
 begin102(&a,&j->lead,24,15,47,15);begin102(&b,&j->truck,46,15,23,15);
 for(int i=0;i<7;i++){verify102(&a,&j->lead);verify102(&b,&j->truck);}
 Job old=*j;
 assert(j->tool.age&&valid(&state)&&store84(0));
 init();memset(checked85,0,sizeof checked85);
 assert(recall84(0));j=&JOB54(0);assert(!memcmp(&old,j,sizeof old));
 for(int i=0;i<24;i++){verify102(&a,&j->lead);verify102(&b,&j->truck);}
 assert(!j->tool.age);
}
// SCEN5. A passing machine on the front cell must not mask a parked
// machine directly behind it when choosing an orientation on arrival.
static void parking102(void){
 init();N=5;H.size=0;
 for(int i=outOffset[N];i<outOffset[N+1];i++){
  CAR(i)=(Vehicle){.x=10,.y=10,.toX=10,.toY=10};
 }
 CAR(54)=(Vehicle){.x=69,.y=38,.toX=68,.toY=38,.h=4};
 CAR(61)=(Vehicle){.x=69,.y=39,.toX=69,.toY=39,.h=2};
 CAR(59)=(Vehicle){.x=69,.y=39,.toX=69,.toY=38,.h=0};
 driveOne(59);
 assert(CAR(59).x==69&&CAR(59).y==38&&(CAR(59).h&2));
 driveOne(54);assert(vehicleHere(69,38,59)<0);
}
int main(void){
 compare102();cross102(0);cross102(1);harvest102();weekly102();resume102();parking102();
 puts("R102 route, history, tow, farm traffic and weekly cleanup OK");
 return 0;
}
