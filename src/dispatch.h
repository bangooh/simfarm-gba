// Each job owns its reservations. References 1..212 are SSM units,
// 213..596 identify shed slots, LEASE_ID temporary leases, and 600+ outdoor purchases.
static int assigned(int id){
 if(id&&EXTRA.courier.ref==id)return 1;
 for(int i=0;i<E.fields;i++){
  Job*j=&JOB54(i);
  if(j->lead.ref==id||j->tool.ref==id||j->truck.ref==id)return 1;
 }
 return 0;
}
static int rigHome(int id,int axis){
 if(isYard102(id)){Vehicle*v=&yard102[id-YARD_ID102].car;return axis?v->y:v->x;}
 if(id==LEASE_ID)return axis?(TOWNBASE%12)*8+5:(TOWNBASE/12)*8+1;
 if(id<=212){
  const u8*r=fleetData[id-1];
  if(!r[6])return r[1+axis];
  Vehicle*v=&CAR(r[6]-1);return axis?v->y:v->x;
 }
 int k=id-213;return axis?storageY88(k/12,k%12):storageX88(k/12,k%12);
}
static int getRig(Rig*u,int type,int x,int y){
 if(u->ref)return 1;
 int best=0,dist=20001;
 for(int i=fleetOffset[N];i<fleetOffset[N+1];i++){
  const u8*r=fleetData[i];if(r[0]!=(type==6?7:type)||state.wear[i]>=192)continue;
  if(r[6]){Vehicle*v=&CAR(r[6]-1);if(v->x!=v->toX||v->y!=v->toY)continue;}
  int d=dist2(x-rigHome(i+1,0),y-rigHome(i+1,1));
  if(d<dist&&!assigned(i+1)){best=i+1;dist=d;}
 }
 for(int k=0;k<12*E.stores;k++)if(MATE(k)&&BIN(k/12)[k%12]==type+1&&WEAR(k)<192){
  int d=dist2(x-rigHome(k+213,0),y-rigHome(k+213,1));
  if(d<dist&&!assigned(k+213)){best=k+213;dist=d;}
 }
 if(u!=&EXTRA.courier)for(int k=0;k<yardCount102;k++){
  YardRig102*r=yard102+k;
  if(r->item!=type+1||r->wear>=192||r->car.x!=r->car.toX||r->car.y!=r->car.toY)continue;
  int d=dist2(x-r->car.x,y-r->car.y);
  if(d<dist&&!assigned(YARD_ID102+k)){best=YARD_ID102+k;dist=d;}
 }
 if(!best&&L.lease&&debit(P(type)/2)){
  BOOK81.leases+=P(type)/2;best=LEASE_ID;
 }
 if(!best)return 0;
 *u=(Rig){best,rigHome(best,0),rigHome(best,1),4,0};return 1;
}
static void returnRig(Rig*u,int work){
 if(isYard102(u->ref))wear92(u->ref,work);
 int i=u->ref-1;
 if(i>=0&&i<212)state.wear[i]=clip(state.wear[i]+work+state.usage[i]/4,255);
 if(i>=212&&i<LEASE_ID-1){i-=212;WEAR(i)=clip(WEAR(i)+work+USAGE(i)/4,255);}
 *u=(Rig){0};
}
static int purchaseWear(int left){
 for(int k=0;k<E.stores*12&&left>0;k++)if(MATE(k)){
  left--;if(assigned(k+213))continue;
  if(++USAGE(k)>=5){USAGE(k)=0;WEAR(k)=clip(WEAR(k)+2,255);}
  if(WEAR(k)==255){
   int id=BIN(k/12)[k%12]-1;
   if((unsigned)id<7){
    BIN(k/12)[k%12+MATE(k)-1]=BIN(k/12)[k%12]=0;
    machineSale81(P(id)>>3);L.consumed[id]++;
   }
   WEAR(k)=USAGE(k)=MATE(k)=0;left--;
  }
 }
 return left;
}
// On a new leg DOS 0xFA16 fills the three previous cells with the
// origin. Each move is cardinal, so the last heading plus four bits
// reconstruct all three cells. An attached tool never travels on its
// own. Its unused travel counter stores the lead and truck nibbles
// respectively, preserving the size and layout of the save records.
static u8 *turns102(Rig*u,int*shift,int*attached){
 for(int i=0;i<E.fields;i++){
  Job*j=&JOB54(i);
  if(u==&j->lead||u==&j->truck){
   if(u==&j->lead&&j->stage>=2)*attached=j->tool.ref;
   *shift=(u==&j->truck)?4:0;return &j->tool.age;
  }
 }
 return 0; // Only old saves can have a courier in flight.
}
static int haul(Rig*u,int x,int y){
 if((unsigned)x>=96||(unsigned)y>=96)return 0;
 if(u->x==x&&u->y==y){u->age=0;return 1;}
 int shift=0,attached=0;
 u8*turns=turns102(u,&shift,&attached);
 // R91 delays lacked the high bit. R92's 0x40 search flag is ignored.
 int moves=(u->age&128)?(u->age&63):0;
 int headings=((u->h&6)>>1)|(turns?(((*turns>>shift)&15)<<2):0);
 int px=u->x,py=u->y;
 u8 hist[6];
 for(int i=0;i<3;i++){
  if(i<moves&&(i==0||turns)){
   int dir=(headings>>(i*2)&3)*2;
   px-=stepX[dir];py-=stepY[dir];
  }
  hist[i*2]=px;hist[i*2+1]=py;
 }
 int face=steer92(u->x,u->y,x,y,hist);
 int nx=x,ny=y;
 if(face>=0){
  nx=u->x+stepX[face];ny=u->y+stepY[face];u->h=face;
  dirtStep103(u->ref,attached,nx,ny);
  if(tow92(u->ref,++moves,nx==x&&ny==y)){nx=x;ny=y;}
 }
 u->age=(nx==x&&ny==y)?0:128+moves;
 if(turns){
  int prior=moves>1?(headings&15):0;
  *turns=(*turns&~(15<<shift))|((u->age?prior:0)<<shift);
 }
 impact54(nx,ny);u->x=nx;u->y=ny;
 return 0;
}
static void follow(Job*j){
 Rig*u=&j->lead,*v=&j->tool;
 if(v->ref){v->x=clip(u->x-stepX[u->h],95);v->y=clip(u->y-stepY[u->h],95);v->h=u->h;}
}
static int idleHome(Rig*u){
 if(!u->ref)return 1;
 return haul(u,rigHome(u->ref,0),rigHome(u->ref,1));
}
// A manual treatment is accepted only on idle or growing land. DOS
// 0x26D50..0x26DB2 consumes the supply before setting substage 1.
static int requestCare103(int i,int care){
 if((unsigned)i>=E.fields||care<1||care>4)return 0;
 Plot*p=&PLOT54(i);Job*j=&JOB54(i);
 if(p->care||j->kind||j->lead.ref||j->truck.ref||(p->f[1]&&p->f[1]!=4))return 0;
 if(!supply(20+care,275))return 0;
 p->care=care;*j=(Job){.kind=4,.paid=1};return 1;
}
// Previously queued treatments may still be waiting for their supplies.
static int supplied103(Job*j,Plot*p){
 if(j->paid)return 1;
 if(!p->care||!supply(20+p->care,275))return 0;
 j->paid=1;return 1;
}
// On the plow return and the planter return the tractor stops one
// cell west of the implement's home. The sprayer uses its home cell.
// DOS 0x1801D, 0x18366 and 0x186C5.
static int dropTool103(Job*j){
 Rig*v=&j->tool;
 if(!v->ref)return 1;
 int x=rigHome(v->ref,0),y=rigHome(v->ref,1);
 if(!haul(&j->lead,clip(x-(j->kind==3),95),y)){follow(j);return 0;}
 returnRig(v,2);return 1;
}
static void runJob(int i){
 Job*j=&JOB54(i);Plot*p=&PLOT54(i);int x=FIELD54(i)[0],y=FIELD54(i)[1];
 if(!j->kind){
  if(p->f[1]==5||p->f[1]==3)j->kind=p->f[1];
  else if(p->care)j->kind=4;
  else return;
  j->hand=j->kind==5&&param[G(p->crop)][7]==1;
  if(j->kind==3)return; // DOS 0x18424: planting substage 0 selects 1.
 }
 if(j->kind==4&&p->care&&!j->paid){supplied103(j,p);return;}
 Rig*l=&j->lead,*v=&j->tool,*t=&j->truck;
 int harvest0=j->kind==5;
 switch(j->stage){
 case 0:
  if(j->hand){
   // DOS 0x16204: pay the crew once, then wait at substage 11 for a truck.
   if(!j->paid){if(!debit(500))return;j->paid=1;}
   if(!getRig(t,6,x,y))return;
   for(int k=0;k<16;k++)MARKERS(i)[k]=0;
   for(int k=0;k<64;k++)if((draw()&7)<6)MARKERS(i)[k>>2]|=(1+(draw()&1))<<((k&3)*2);
   j->stage=4;return;
  }
  // DOS 0x185C8/0x17D88/0x18090: reserve one unit per field pass.
  if(!l->ref){getRig(l,harvest0?4:0,x,y);return;}
  if(!v->ref){
   if(!getRig(v,harvest0?5:j->kind==4?3:j->paid?2:1,x,y)||harvest0)return;
  }
  // DOS 0x157C5 sends the combine to the cell west of the header even
  // before a truck is available. Reserving the truck starts substage 3.
  if(harvest0&&!getRig(t,6,x,y)){haul(l,clip(v->x-1,95),v->y);return;}
  j->stage=1;return;
 case 1:
  // DOS 0x180F2 offsets the planter, unlike the plow and sprayer.
  if(haul(l,clip(v->x-(harvest0||(j->kind==3&&j->paid)),95),v->y)){j->stage=2;sound=FX_PLOPITEM;}
  break;
 case 2:
  if(haul(l,x,y)){j->stage=3;j->step=0;}
  follow(j);break;
 case 3:{
  int row0=j->step/10,col=j->step%10;
  l->x=clip(x+((row0&1)?8-col:col-1),95);l->y=y+row0;l->h=row0&1?6:2;follow(j);
  if(++j->step<80)break;
  if(j->kind==3&&!j->paid){j->stage=7;return;}
  if(harvest0){
   // A truck may still be approaching while the header is released.
   u8 truckTurns=v->age&240;
   returnRig(v,2);
   if(t->age)v->age=truckTurns;
   j->stage=4;
  }
  else{
   if(j->kind==3){resetCrop(i,1,0);p->f[2]=(NOW+1)&3;L.planted++;}
   else if(p->care)careFor(i);
   j->stage=6;
  }
  return;
 }
 case 4:
  if(!t->ref||!haul(t,clip(x-2,95),y))return;
  if(!DEAL54(i))j->bin=siloFor(i)+1;
  if(!j->bin)collect(i,-1);
  j->stage=5;
  return;
 case 5:{
  int k=j->bin-1;
  if(!haul(t,k<0?0:SILO54(k)[0],k<0?32:SILO54(k)[1]))return;
  if(k>=0){collect(i,LOT54(k)||BROKEN54(k)?-1:k);sound=FX_COMPBEEP;}
  j->stage=6;return;
 }
 case 6:
  if(!dropTool103(j))return;
  if(idleHome(l)&&idleHome(t)){returnRig(l,2);returnRig(t,0);*j=(Job){0};}
  return;
 case 7:
  if(dropTool103(j)){j->paid=1;j->stage=0;}
  return;
 }
 if(t->ref)haul(t,clip(x-2,95),y);
}
static void dispatch(int n){
 // DOS 0x17D49..0x18CC7 visits fields once in ascending order per pass.
 // A batched update must not let an earlier field consume all its turns
 // before a later field has had a chance to reserve equipment.
 u8 active[FIELD_CAP];int count=0;
 for(int i=0;i<E.fields;i++){
  Plot*p=&PLOT54(i);if(!JOB54(i).kind&&p->f[1]!=3&&p->f[1]!=5&&!p->care)continue;
  active[count++]=i;
 }
 for(int k=0;k<n&&count;k++){
  int left=0;
  for(int a=0;a<count;a++){
   int i=active[a];
   runJob(i);
   if(JOB54(i).kind)active[left++]=i;
  }
  count=left;
 }
}
// At the end of a week finish queued work exactly once, even if blocked.
static void jobDeadline(void){
 for(int i=0;i<E.fields;i++){
  Job*j=&JOB54(i);Plot*p=&PLOT54(i);
  if(!j->kind)continue;
  if(j->kind==3&&p->f[1]==3){resetCrop(i,1,0);L.planted++;}
  if(j->kind==4&&p->care){
   if(supplied103(j,p))careFor(i);
   else{p->care=0;p->last=7;}
  }
  if(j->kind==5&&p->f[1]==5){
   // DOS 0x2E978 discards machine harvests below substage 3. A reserved
   // truck qualifies even in transit. Hand harvests use substages 10..15.
   if(!j->hand&&!j->truck.ref){resetCrop(i,0,0);p->last=5;L.failed++;}
   else collect(i,j->truck.ref?siloFor(i):-1);
  }
  returnRig(&j->lead,2);returnRig(&j->tool,2);returnRig(&j->truck,0);*j=(Job){0};
 }
}
