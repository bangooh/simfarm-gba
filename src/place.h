static int legalCell(int x,int y){
 if((unsigned)x>=96||(unsigned)y>=96)return 0;
 int p=x*96+y;return ground(p)&&!workAt(p);
}
static int depotSlot(void){
 for(int i=0;i<E.stores;i++)if(LOST(i))return i;
 return E.stores<STORE_CAP?E.stores:-1;
}
static int siloSlot(int size){
 // Use contiguous vacant slots, including a gap at the end of the table.
 int first=0,needed=size*size;
 for(int i=0;i<E.capacity;i++){
  if(!BROKEN54(i))first=i+1;
  else if(i+1-first==needed)return first;
 }
 return first+needed<=SILO_CAP?first:-1;
}
static int debris(int p){
 for(int i=0;i<16;i++)if(EXTRA.wreck[i]){
  int a=EXTRA.wreck[i]-1;
  if(inside(p/96,p%96,a/96,a%96,2,2))return i;
 }
 return -1;
}
// A bare rock is removed with one click in DOS. Never bypass confirmation
// for an overlying field, stocked building or other placed object.
static int bareRock101(void){
 int p=tx*96+ty;
 return rock101(p)&&hitField()<0&&hitDepot()<0&&hitSilo()<0&&stationAt(tx,ty)<0&&
        debris(p)<0&&workTile(tx,ty)==naturalTile(p,baseAt(p));
}
static const char *demolition(void){
 int p=tx*96+ty;
 if(F.cash<25)return "LOW CASH";
 if(debris(p)>=0)return 0;
 if(animalAt(tx,ty)>=0||vehicleHere(tx,ty,-1)>=0)return "OCCUPIED";
 if(waterAt(tx,ty)>=0)return 0;
 if(hitDepot()>=0){
  for(int i=0;i<E.fields;i++)if(JOB54(i).kind)return "BUSY";
  return 0;
 }
 if(hitSilo()>=0||stationAt(tx,ty)>=0||kind(p)||switchTile(p)||naturalObstacle(p))return 0;
 return "NO OBJECT";
}
static const char *denied(void){
 if(project==7){
  int j=hitField();
  if(j<0)return demolition();

  if(JOB54(j).kind||PLOT54(j).f[1]==3||PLOT54(j).f[1]==5||PLOT54(j).care)return "FIELD BUSY";
  if(DEAL54(j))return "CONTRACT ACTIVE";
  if(F.cash<(u32)projectCost(project))return "LOW CASH";
  return 0;
 }
 if(!project&&E.fields>=FIELD_CAP)return "FIELD LIMIT";
 if(project>=3&&depotSlot()<0)return "DEPOT LIMIT";
 if(project==1&&siloSlot(1)<0)return "SILO LIMIT";
 if(project==2&&siloSlot(2)<0)return "SILO LIMIT";
 if(!project&&Q(25+seedSlot)<=0&&!L.buy)return "NO SEED";
 if(F.cash<(u32)projectCost(project))return "LOW CASH";
 for(int i=0;i<widths[project];i++)for(int j=0;j<heights[project];j++)
  if(!legalCell(tx+i,ty+j))return "BLOCKED";
 return 0;
}
static int structure101(void){
 return blueprint&&project==7&&(hitDepot()>=0||hitSilo()>=0||hitField()>=0||waterAt(tx,ty)>=0);
}
static void removeSite101(int i){
 int kind0=H.sites[i][0],n=1+(kind0==15);
 for(int x=0;x<n;x++)for(int y=0;y<n;y++){
  int px=H.sites[i][1]+x,py=H.sites[i][2]+y;
  if(px<96&&py<96)scar(px*96+py);
 }
 if(F.bought[kind0])F.bought[kind0]--;else if(Q(kind0)>0)L.consumed[kind0]++;
 for(int k=0;k<32;k++){
  if(H.order[k]==i+1)H.order[k]=0;
  else if(H.order[k]>i+1)H.order[k]--;
 }
 --H.siteN;
 for(int j=i;j<H.siteN;j++){
  H.level[j]=H.level[j+1];
  for(int k=0;k<3;k++)H.sites[j][k]=H.sites[j+1][k];
 }
 H.level[H.siteN]=0;
 for(int k=0;k<3;k++)H.sites[H.siteN][k]=0;
 flow();
}
static void placeKey(int k,int d){
 if(armed&&structure101()){if(k&2){armed=0;return;}if(!(k&1))return;k=1;}
 if(k&2){
  if(armed)armed=0;
  else{blueprint=0;if(project>0&&project<7)mode=CATALOG;}
  return;
 }
 if(k&8){armed=blueprint=0;desktop();return;}
 if(k&240){armed=0;seek(tx+!!(k&16)-!!(k&32),ty+d);}
 if(project!=7){
  if(tx-X+widths[project]>30)X=clip(tx+widths[project]-30,66);
  if(ty-Y+heights[project]>20)Y=clip(ty+heights[project]-20,76);
 }
 if(!(k&1))return;
 if(denied()){sound=FX_UHOH;return;}
 int removeRock=project==7&&bareRock101();
 if(!armed&&!removeRock&&(project==7||!project)){armed=1;return;}
 if(project==7){
  if(!debit(projectCost(project)))return;EXTRA.ledger[0][9]+=projectCost(project);
  int p=tx*96+ty,j=hitField(),w=debris(p);
  if(j>=0)removePlot(j);
  else if(w>=0)EXTRA.wreck[w]=0;
  else if(waterAt(tx,ty)>=0)removeSite101(waterAt(tx,ty));
  else if(!wreckBuilding(tx,ty)){
   int b=stationAt(tx,ty);if(b>=0)H.feeders[b]=(Supply){0};
   scar(p);flow();
  }
  if(j<0){blueprint=1;armed=0;sound=FX_BULLDOZE;return;}
 }else if(!project){
  int i=E.fields++;I=i;
  u8*a=FIELD54(i);a[0]=tx;a[1]=ty;a[2]=0;a[3]=8;a[4]=seedSlot;
  for(int j=0;j<8;j++)BARE54(i)[j]=0;Plot*p=&PLOT54(i);for(u32 j=0;j<sizeof(Plot);j++)((u8*)p)[j]=0;
  p->f[0]=p->anchor=NOW;p->rotation=p->crop=seedSlot;
  p->f[6]=2*L.wet;PLAN54(i)=DEAL54(i)=0;
  plant(i,seedSlot);tally(i);
 }else{
  if(!debit(projectCost(project)))return;EXTRA.ledger[0][9]+=projectCost(project);
  F.bought[project+7]++;
  if(project<=2){
   int first=siloSlot(project);if(first<siloMax[N])JOBS.pad|=2;
   for(int n=0;n<project*project;n++){
    int k=first+n;if(k==E.capacity)E.capacity++;
    BROKEN54(k)=0;SILO54(k)[0]=tx;SILO54(k)[1]=ty;LOT54(k)=0;QUALITY54(k)=0;
   }
  }else{
   int i=depotSlot();if(i<nstore[N])JOBS.pad|=1;if(i==E.stores)E.stores++;
   LOST(i)=0;
   RELEASED(i)[0]=RELEASED(i)[1]=255;
   for(int k=0;k<12;k++){
    int j=i*12+k;BIN(i)[k]=0;MATE(j)=USAGE(j)=WEAR(j)=0;
   }
   u16*b=D(i);b[0]=63+project;b[1]=tx;b[2]=ty;
   b[3]=widths[project]*heights[project];b[4]=0;
  }
 }
 armed=0;blueprint=project==7||(repeatBuy72&&project>0&&project<7);alert=project==7?16:15;sound=project==7?FX_BULLDOZE:FX_PLOPITEM;
}
static void projectView(void){
 if(project!=7&&!(project>0&&(hitDepot()>=0||hitSilo()>=0))){
  stamp(tx,ty,project);
  for(int i=0;i<widths[project];i++)for(int j=0;j<heights[project];j++)
   if(!legalCell(tx+i,ty+j)&&inside(tx+i,ty+j,X,Y,30,20))text(tx+i-X,ty+j-Y,"X");
 }
 int y=ty-Y>=10?0:18;
 clear(y,2);text(0,y,project?buildingName(project):cropName[G(seedSlot)]);
 const char*err=denied();
 if(err)text(16,y,err);else money(18,y,projectCost(project));
 if(project>0&&project<7){text(0,y+1,"D-PAD:MOVE B:BACK A:BUY");return;}
 if(project==7&&!err&&bareRock101()){text(0,y+1,"D-PAD:MOVE B:BACK A:BULLDOZE");return;}
 text(0,y+1,armed?(project==7&&(hitDepot()>=0||hitSilo()>=0)?"LOSE CONTENTS? B:NO A:YES":"B:CANCEL  A:CONFIRM"):"D-PAD:MOVE B:BACK A:SELECT");
}
