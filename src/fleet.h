// Initial vehicle positions are indexed by SSM record order.
#define CAR(i) (*((i)<SCEN_CARS102?&state.vehicles[i]:&yard102[(i)-SCEN_CARS102].car))
static int carRef102(int i){return i<SCEN_CARS102?outIndex[i]+1:YARD_ID102+i-SCEN_CARS102;}
static int carWear102(int i){return i<SCEN_CARS102?state.wear[outIndex[i]]:yard102[i-SCEN_CARS102].wear;}
static int TYPE(int i){
 if(i<SCEN_CARS102)return fleetData[outIndex[i]][0];
 int item=yard102[i-SCEN_CARS102].item;
 return item==7?7:item-1;
}
static int outdoorIndex102(int i){return i==outOffset[N+1]?SCEN_CARS102:i;}
static int carGone102(int i){return i<SCEN_CARS102?retired(outIndex[i]):!yard102[i-SCEN_CARS102].item;}
#define OUTDOOR102(i) for(int i=outdoorIndex102(outOffset[N]);i<SCEN_CARS102+yardCount102;i=outdoorIndex102(i+1))
static void clearYard102(int k){
 L.consumed[yard102[k].item-1]++;
 yard102[k]=(YardRig102){0};
 while(yardCount102&&!yard102[yardCount102-1].item)yardCount102--;
}
static int twoCells(int t){return t==4||t==5||t==7;}
static int assigned(int);
static int vehicleHere(int x,int y,int omit){
 OUTDOOR102(i)if(i!=omit&&!carGone102(i)){
  Vehicle*v=&CAR(i);int dx=x-v->x,dy=y-v->y;
  if(!dx&&!dy&&!assigned(carRef102(i)))return i;
  if(twoCells(TYPE(i))&&dx==!!(v->h&2)&&dy==!(v->h&2)&&!assigned(carRef102(i)))return i;
 }
 return -1;
}
static int workers91(int,int);
// A new order must have two free cells. Once the front has reached
// its target, temporary through traffic on that same front cell cannot
// determine which way the trailing half of a machine should park.
enum { CHECK_BOTH102=1, CHECK_REAR102=2 };
static int parkingCost92(int i,int x,int y,int h,int traffic){
 Vehicle*v=&CAR(i);int score=0;
 for(int j=0;j<=twoCells(TYPE(i));j++){
  int u=x+j*!!(h&2),w=y+j*!(h&2);
  if((unsigned)u>=96||(unsigned)w>=96||stationAt(u,w)>=0||occupied(u,w)||
     animalAt(u,w)>=0||((traffic==CHECK_BOTH102||(traffic==CHECK_REAR102&&j))&&(vehicleHere(u,w,i)>=0||workers91(i>=SCEN_CARS102?-1:i,u*96+w))))return 20000;
  int t=workTile(u,w);
  if(t==118||t==119||(t>=150&&t<=173)||(t>=188&&t<=191))continue;
  if(t<15||t>30)return 20000;
  if(!j)score=85;
 }
 // DOS 0xFEFA returns zero before terrain/history scoring close to the goal.
 // Still enforce valid footprints and occupancy above.
 if(dist2(x-v->toX,y-v->toY)<=4)return 0;
 for(int j=0;j<6;j+=2)if(v->hist[j]==x&&v->hist[j+1]==y)return score+200;
 return score;
}
static int driveCost(int i,int x,int y,int h){
 return parkingCost92(i,x,y,h,CHECK_BOTH102);
}
#include "route.h"
// Machine references use the same numbering as getRig. Temporary
// leases never debit wear to the nearest owned machine. DOS 0x11972.
static void wear92(int ref,int points){
 if(isYard102(ref)){
  YardRig102*r=yard102+(ref-YARD_ID102);
  r->wear=clip(r->wear+points+r->usage/4,255);return;
 }
 if(ref<=0||ref>=LEASE_ID)return;
 int k=ref-1;
 if(k<212){
  if(fleetData[k][0]==6)return;
  state.wear[k]=clip(state.wear[k]+points+state.usage[k]/4,255);
 }else{
  k-=212;
  WEAR(k)=clip(WEAR(k)+points+USAGE(k)/4,255);
 }
}
// The count is advanced only AFTER an actual move that did not arrive.
// A complete three-way blockage does not consume a step or add tow wear.
static int tow92(int ref,int count,int arrived){
 if(arrived||count<64)return 0;
 wear92(ref,10);return 1;
}
// DOS 0x1014E..0x10199 shares one counter between all moving units.
// The 11th dirt step wears the machine and its attached implement.
static void dirtStep103(int ref,int attached,int x,int y){
 int tile=workTile(x,y);
 if(tile>=15&&tile<=30&&++state.offroad[N]>10){
  state.offroad[N]=0;wear92(ref,2);
  if(attached)wear92(attached,2);
 }
}
static int outside92(int x,int y,int h,int wide){
 return (unsigned)(x+(wide&&!!(h&2)))>=96||(unsigned)(y+(wide&&!(h&2)))>=96;
}
static void driveOne(int i){
 Vehicle*v=&CAR(i);int gx=v->toX,gy=v->toY;
 if(v->x==gx&&v->y==gy){v->pad=0;return;}
 int dir=steer92(v->x,v->y,gx,gy,v->hist);
 int x=v->x,y=v->y,wide=twoCells(TYPE(i));
 int nx=dir>=0?x+stepX[dir]:gx,ny=dir>=0?y+stepY[dir]:gy;
 if(dir>=0&&outside92(nx,ny,dir,wide)){dir=-1;nx=gx;ny=gy;}
 int id=carRef102(i)-1;
 for(int j=5;j>1;j--)v->hist[j]=v->hist[j-2];
 v->hist[0]=dir<0?gx:x;v->hist[1]=dir<0?gy:y;
 dirtStep103(id+1,0,nx,ny);
 int n=(v->pad&63)+1;
 if(tow92(id+1,n,nx==gx&&ny==gy)){nx=gx;ny=gy;}
 int h=dir>=0?dir:v->h;
 if(wide&&nx==gx&&ny==gy){
  // On a tow the incoming orientation need not fit the selected spot.
  if(outside92(nx,ny,h,1)||parkingCost92(i,nx,ny,h,CHECK_REAR102)>=20000){
   if(!outside92(nx,ny,h^2,1)&&parkingCost92(i,nx,ny,h^2,CHECK_REAR102)<20000)h^=2;
   else if(outside92(nx,ny,h,1)||(parkingCost92(i,nx,ny,h,0)>=20000&&
           parkingCost92(i,nx,ny,h^2,0)<20000))h^=2;
  }
 }
 v->x=nx;v->y=ny;v->h=h;
 v->pad=(nx==gx&&ny==gy)?0:n;
}
// During pickup, head-on passage and towing several units can temporarily
// share one physical tile. Draw the first machinery sprite at that tile once.
#if !defined(HOSTCHECK) || defined(TEST_DRAW92)
static int drawCell92(u32 *rows,int x,int y){
 if((unsigned)x>=30||(unsigned)y>=20)return 0;
 u32 mask=1u<<x;
 if(rows[y]&mask)return 0;
 rows[y]|=mask;return 1;
}
#endif
#include "dispatch.h"
static void stepCourier(void);
static void vehicleSteps(int n){
 for(int j=0;EXTRA.phase&&j<n;j++)stepCourier();
 dispatch(n);
 OUTDOOR102(i)if(!carGone102(i)){
  Vehicle*v=&CAR(i);
  for(int j=0;j<n&&(v->x!=v->toX||v->y!=v->toY);j++)driveOne(i);
 }
}
static void retireMachine(int i){
 const u8*r=fleetData[i];int id=r[0]==7?6:r[0];
 if(r[6]){
  Vehicle*v=&CAR(r[6]-1);if(v->x!=v->toX||v->y!=v->toY)return;
 }else{
  for(int b=0;b<E.stores;b++){
   int k=storage88(b,r[1],r[2]);
   if(LOST(b)||(unsigned)k>=D(b)[3]||initial88(b,k)!=id+1)continue;
   RELEASED(b)[k>>3]|=1<<(k&7);
   if(twoCells(r[0])){
    int l=storage88(b,r[1]+!!(r[3]&2),r[2]+!(r[3]&2));
    if((unsigned)l<D(b)[3]&&initial88(b,l)==id+1)RELEASED(b)[l>>3]|=1<<(l&7);
   }
   break;
  }
 }
 state.usage[i]=255;L.consumed[id]++;machineSale81(P(id)>>3);
}
static int aircraftCount102(void){return !!JOBS.hangar+!!EXTRA.parked+planeCount102;}
static int planeLot102(int i){
 return !i?JOBS.hangar:i==1?EXTRA.parked:planes102[i-2].lot;
}
static SparePlane102 getPlane102(int i){
 if(!i)return (SparePlane102){JOBS.hangar,JOBS.fuel,JOBS.tank,JOBS.damage,JOBS.chemical,EXTRA.planeAge};
 if(i==1)return (SparePlane102){EXTRA.parked,EXTRA.fuel,EXTRA.tank,EXTRA.damage,EXTRA.chemical,EXTRA.otherAge};
 return planes102[i-2];
}
static void putPlane102(int i,SparePlane102 p){
 if(!i){
  JOBS.hangar=p.lot;JOBS.fuel=p.fuel;JOBS.tank=p.tank;
  JOBS.damage=p.damage;JOBS.chemical=p.chemical;EXTRA.planeAge=p.age;
 }else if(i==1){
  EXTRA.parked=p.lot;EXTRA.fuel=p.fuel;EXTRA.tank=p.tank;
  EXTRA.damage=p.damage;EXTRA.chemical=p.chemical;EXTRA.otherAge=p.age;
 }else planes102[i-2]=p;
}
static void removePlane102(int i){
 if(planeCount102){
  int last=1+planeCount102--;
  if(i!=last)putPlane102(i,getPlane102(last));
 }else putPlane102(i,(SparePlane102){0});
 if(F.bought[7])F.bought[7]--;
}
static void fleetWeek(void){
 for(int k=0;k<yardCount102;k++){
  YardRig102*r=yard102+k;
  if(!r->item||assigned(YARD_ID102+k))continue;
  if(++r->usage>=5){r->usage=0;r->wear=clip(r->wear+2,255);}
  if(r->wear==255&&r->car.x==r->car.toX&&r->car.y==r->car.toY){
   machineSale81(P(r->item-1)>>3);clearYard102(k);
  }
 }
 int left=aircraftCount102();
 for(int i=fleetOffset[N];i<fleetOffset[N+1];i++)left+=!retired(i);
 for(int k=0;k<E.stores*12;k++)left+=!!MATE(k);
 for(int i=fleetOffset[N];i<fleetOffset[N+1]&&left>0;i++){
  if(retired(i))continue;
  left--;if(assigned(i+1))continue;
  if(++state.usage[i]>4){
  state.wear[i]=clip(state.wear[i]+1+state.usage[i]/4,255);state.usage[i]=0;}
  if(state.wear[i]==255){retireMachine(i);left-=retired(i);}
 }
 purchaseWear(left);
 // Removal fills the vacancy with the already-processed last aircraft.
 for(int j=1+planeCount102;j>=0;j--){
  SparePlane102 p=getPlane102(j);
  if(!p.lot)continue;
  if(++p.age>4){p.age=0;p.damage=clip(p.damage+2,255);}
  if(p.damage==255){
   removePlane102(j);machineSale81(P(7)>>3);sound=FX_EXPLODE;
  }else putPlane102(j,p);
 }
}
static int machinePrice(int);
static int sellMachine(int,int);
