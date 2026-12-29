// Physical slots are column-major. Keep the source intact until the drop succeeds.
static int held54;
static int owner(int);static int sellMachine(int,int);
static int hitDepot(void),hitSilo(void);
static int lotAt54(int filled){
 int a=hitSilo();if(a<0)return -1;
 for(int i=a;i<E.capacity&&SILO54(i)[0]==SILO54(a)[0]&&SILO54(i)[1]==SILO54(a)[1];i++)
  if(!BROKEN54(i)&&!!LOT54(i)==filled)return i;
 return -1;
}
static int bin54(int b,int j){
 if((unsigned)b>=E.stores||LOST(b)||(unsigned)j>=D(b)[3])return 0;
 if(BIN(b)[j])return BIN(b)[j];
 return initial88(b,j);
}
static int cell54(int b){
 int j=storage88(b,tx,ty);return j<D(b)[3]?j:-1;
}
static int originalRig54(int b,int j){
 for(int i=fleetOffset[N];i<fleetOffset[N+1];i++){
  const u8*r=fleetData[i];
  if(!r[6]&&!retired(i)&&!assigned(i+1)&&r[1]==storageX88(b,j)&&r[2]==storageY88(b,j))return i;
 }
 return -1;
}
static int canHandle54(int b,int j){
 int v=bin54(b,j);
 if(!v||(EXTRA.phase&&EXTRA.phase<4&&EXTRA.source==b*12+j))return 0;
 if(v>=22&&v<=41)return 1;
 if(v>7)return 0;
 return MATE(b*12+j)?!assigned(213+b*12+j):originalRig54(b,j)>=0;
}
static int moveCargo54(void){
 int b=hitDepot(),j=b<0?-1:cell54(b);
 if(!held54){
  int s=stationAt(tx,ty);
  if(s>=0){held54=401+s;return 1;}
  if(b>=0){
   int animal=animalAt(tx,ty);
   if(animal>=0&&D(b)[0]>=68)delivery=8+animal;
   else if(j>=0&&canHandle54(b,j))held54=1+b*12+j;
   else alert=13;
   return 1;
  }
  int q=lotAt54(1);if(q>=0){held54=501+q;return 1;}
  return 0;
 }
 if(owner(tx/8*12+ty/8)!=1){alert=13;return 1;}
 if(held54>=501){
  int q=lotAt54(0),u=held54-501;
  if(q<0||!LOT54(u)){alert=13;return 1;}
  LOT54(q)=LOT54(u);QUALITY54(q)=QUALITY54(u);LOT54(u)=QUALITY54(u)=0;
 }else if(held54>=401){
  if(!ground(tx*96+ty)||kind(tx*96+ty)||(!tx&&!ty)){alert=13;return 1;}
  Supply*r=&H.feeders[held54-401];r->x=tx;r->ytype=(r->ytype&128)+ty;
 }else{
  int k=held54-1,a=k/12,u=k%12,id=bin54(a,u)-1;
  if(b<0||!canHandle54(a,u)){alert=13;return 1;}
  int span=j>=0?space(b,j,id):0;
  // A preset barn can start with single-cell machinery. MOVE may return
  // the matching type to its original bay, never to an occupied or rebuilt
  // stall. Keep BUY and the general storage rules unchanged.
  if(!span&&j>=0&&id<4&&D(b)[0]>=68&&!customDepot(b)&&
     INITIAL(b,j)==id+1&&freecell(b,j))span=1;
  if(!span){for(j=0;j<D(b)[3];j++)if((span=space(b,j,id)))break;}
  if(!span){alert=5;return 1;}
  int purchased88=BIN(a)[u];
  if(id<7){
   int z=b*12+j;
   if(!MATE(k)){
    int i=originalRig54(a,u);if(i<0)return 1;
    u8 wear0=state.wear[i],age0=state.usage[i];
    if(!sellMachine(i+1,1))return 1;
    L.consumed[id]--;WEAR(z)=wear0;USAGE(z)=age0;
   }else{
    BIN(a)[u+MATE(k)-1]=0;
    WEAR(z)=WEAR(k);USAGE(z)=USAGE(k);
   }
   BIN(b)[j+span-1]=id+1;MATE(z)=span;
   MATE(k)=WEAR(k)=USAGE(k)=0;
  }
  if(purchased88)BIN(a)[u]=0;else RELEASED(a)[u>>3]|=1<<(u&7);
  BIN(b)[j]=id+1;
 }
 held54=0;sound=FX_PLOPITEM;return 1;
}
static int open54(void){return mode==MAP&&(delivery==7||delivery==BUY_STORE101)&&!tool&&!blueprint?hitDepot():-1;}
static int slotArt54[12];
static void interior54(void){
 int b=open54();if(b<0)return;
 for(int j=0;j<D(b)[3];j++){
  int x=storageX88(b,j)-X,y=storageY88(b,j)-Y,id=bin54(b,j)-1;
  if((unsigned)x>=30||(unsigned)y>=20)continue;
  int t=217;
  if(id>=25&&id<41)t=832+id-25;
  else if((unsigned)id<7||(id>=21&&id<=24)){
   slotArt54[j]=id>=21?id-14:id>=4&&!MATE(12*b+j)?11+id-4:id;
   t=944+j;
  }
  view[32*y+x]=t;
 }
}
// Reservations keep the original inventory count until delivery is committed.
static void stepCourier(void){
 int src=EXTRA.source,dst=EXTRA.dest,a=src/12,b=dst/12;
 Rig*u=&EXTRA.courier;
 if(EXTRA.phase==4){if(idleHome(u)){returnRig(u,2);EXTRA.phase=0;}return;}
 if(!EXTRA.barrel||bin54(a,src%12)!=EXTRA.barrel||b>=E.stores||LOST(b)||bin54(b,dst%12)){
  returnRig(u,0);EXTRA.phase=0;return;
 }
 int x=storageX88(a,src%12),y=storageY88(a,src%12);
 if(EXTRA.phase==1){if(getRig(u,0,x,y))EXTRA.phase=2;return;}
 if(EXTRA.phase==2){if(haul(u,x,y))EXTRA.phase=3;return;}
 if(!haul(u,storageX88(b,dst%12),storageY88(b,dst%12)))return;
 if(BIN(a)[src%12])BIN(a)[src%12]=0;else RELEASED(a)[src%12>>3]|=1<<((src%12)&7);
 BIN(b)[dst%12]=EXTRA.barrel;EXTRA.phase=4;sound=FX_PLOPITEM;
}
