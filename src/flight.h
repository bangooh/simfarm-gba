// A parked plane fits in five previously reserved bytes of each R36 farm.
// Airborne control is modal. File operations resume after landing.
typedef struct {int screen,row,dir,alt,spray,wearTick,chemTick,phase,clock,turns,altDelay;} Flight;
static Flight jet;
static int airDirty80;
static int toolY80(int index){return 12+44*index;}
static void selectAircraft102(int i){
 SparePlane102 p=getPlane102(i);
 putPlane102(i,getPlane102(0));putPlane102(0,p);
 if(i==1)EXTRA.second^=1;
}
static int occupiedAirport102(int lot){
 for(int i=0;i<2+planeCount102;i++)if(planeLot102(i)==lot)return 1;
 return 0;
}
static int parkedX101(int i){return (planeLot102(i)-1)/12*8+5;}
static void drawAircraft(void){
 for(int i=0;i<18+planeCount102;i++){
  int p=i<16?EXTRA.wreck[i]:i==16&&jet.screen==2?0:planeLot102(i-16);
  if(!p)continue;
  p--;int a=i<16?p/96:parkedX101(i-16),b=i<16?p%96:p%12*8+6;
  for(int j=0;j<4;j++){
   int x=a+(j&1),y=b+(j>>1);
   if(inside(x,y,X,Y,30,20))view[(y-Y)*32+x-X]=(i<16?73:71)+(j&1)+40*(j>>1);
  }
 }
}
static int airportAt(int p){return (townByte(p)&15)==5;}
static int airport(void){
 if(JOBS.hangar&&airportAt(JOBS.hangar-1))return JOBS.hangar-1;
 for(int i=0;i<144;i++)if(airportAt(i)&&!occupiedAirport102(i+1))return i;
 return -1;
}
static void buyPlane101(void){
 if(F.cash<P(7)){alert=6;return;}
 int ap=-1,any=0;
 for(int i=0;i<144;i++)if(airportAt(i)){
  any=1;
  if(!occupiedAirport102(i+1)){ap=i;break;}
 }
 mode=MAP;windowRoot=0;
 if(ap<0||equipmentFull102()){event72=any?19:26;return;}
 if(JOBS.hangar&&EXTRA.parked)planes102[planeCount102++]=getPlane102(0);
 else if(JOBS.hangar)selectAircraft102(1);
 debit(P(7));EXTRA.ledger[0][7]+=P(7);JOBS.hangar=ap+1;F.bought[7]++;
 EXTRA.planeAge=JOBS.fuel=JOBS.damage=JOBS.tank=JOBS.chemical=0;
 event72=29;
}
static int parkedPlane101(void){
 for(int i=0;i<2+planeCount102;i++){
  int a=planeLot102(i);
  if(a&&inside(tx,ty,parkedX101(i),(a-1)%12*8+6,2,2)){
   if(i)selectAircraft102(i);
   jet=(Flight){.screen=1};running=elapsed=windowRoot=0;return 1;
  }
 }
 return 0;
}
static int airCost(int r){

 if(r==0)return 255-JOBS.fuel;
 if(r==1)return (255-JOBS.tank)*(P(22+JOBS.chemical)/10);
 if(r==2)return 10*JOBS.damage;
 return 0;
}
static void landJet(void){
 if(!airportAt(tx/8*12+ty/8)){
  for(int j=0;j<16;j++)if(!EXTRA.wreck[j]){EXTRA.wreck[j]=1+tx*96+ty;break;}
  removePlane102(0);
  sound=FX_EXPLODE;alert=29;
 }else alert=28;
 jet=(Flight){0};
}
// Read the whole cross on changes, including releasing one half of a diagonal.
// Leave neutral alone. Repeating a held direction would undo edge reflections.
static int pilotInput(int held,int old){
 int keys=held&~old&3;
 if((held^old)&240)keys|=held&240;
 int lr=held&768;
 if(!lr||lr==768)jet.altDelay=0;
 else if(lr!=(old&768)||!jet.altDelay){keys|=lr;jet.altDelay=12;}
 else if(!--jet.altDelay){keys|=lr;jet.altDelay=4;}
 return keys;
}
static void flyStep(void){
 int check77=++jet.wearTick==17;
 if(check77){
  jet.wearTick=0;if(JOBS.fuel)JOBS.fuel--;if(JOBS.damage<255)JOBS.damage++;
 }
 if(jet.spray&&++jet.chemTick>=5){
  jet.chemTick=0;if(JOBS.tank)JOBS.tank--;else jet.spray=0;
 }
 if(jet.turns){jet.dir=(jet.dir+1)&7;jet.turns--;}
 int h=jet.dir;
 if((unsigned)(tx+stepX[h])>=96)h=(8-h)&7;
 if((unsigned)(ty+stepY[h])>=96)h=(4-h)&7;
 if(h!=jet.dir)jet.turns=0;
 jet.dir=h;seek(tx+stepX[h],ty+stepY[h]);
 if(jet.spray&&!(++jet.phase&3)){
  int i=cropAt(tx,ty);
  if(i>=0){
   Plot*p=&PLOT54(i);int c=JOBS.chemical;
   p->f[11]=clip(p->f[11]+2,255);p->f[8+c]=0;p->roll[c]>>=1;
  }
 }
 if(HAZ[0]){int x=tx-EXT.x,y=ty-EXT.y;if(x*x+y*y<5)jet.alt=0;}
 if(HAZ[0]||HAZ[1]||HAZ[3])stormTicks(2);
 if(!jet.alt||(check77&&(!JOBS.fuel||JOBS.damage>250)))landJet();
}
static void airKey(int k,int d,int h){
 if(jet.screen==2){
  if(k&2){if(airportAt(tx/8*12+ty/8))landJet();return;}
  int dx=!!(k&16)-!!(k&32),dy=!!(k&128)-!!(k&64);
  if(dx||dy){
   int desired=heading(dx,dy);
   if((desired^jet.dir)==4)jet.turns=4;
   else{jet.dir=desired;jet.turns=0;}
  }
  jet.alt=clip(jet.alt+!!(k&256)-!!(k&512),100);
  if(!jet.alt){landJet();return;}
  if((k&1)&&JOBS.tank)jet.spray^=1;
  return;
 }
 if(k&2){jet.screen=0;return;}
 int ap=airport();
 if(ap<0||!JOBS.hangar){jet.screen=0;return;}
 jet.row=wrap(jet.row+d,5);
 if(jet.row==4){if(k&1)jet.screen=0;return;}
 if((k&48)&&h&&jet.row==1){
  // SIMFARM.EXE 30A13, 30A89, 30AEF: settle at previous price, clear, then select.
  int refund=JOBS.tank*(P(22+JOBS.chemical)/10);
  F.cash+=refund;L.expense=L.expense>(u32)refund?L.expense-refund:0;
  JOBS.tank=0;JOBS.chemical=wrap(JOBS.chemical+h,3);
 }
 if(!(k&1))return;
 if(jet.row<3&&!airCost(jet.row)){sound=FX_UHOH;return;}
 if(!debit(airCost(jet.row))){alert=6;return;}
 if(jet.row<3){EXTRA.ledger[0][jet.row==1?6:7]+=airCost(jet.row);sound=FX_PLOPITEM;}
 if(!jet.row)JOBS.fuel=255;
 if(jet.row==1)JOBS.tank=255;
 if(jet.row==2)JOBS.damage=0;
 if(jet.row==3){
  // DOS checks fuel and wear on the first periodic update after takeoff.
  JOBS.hangar=ap+1;jet=(Flight){.screen=2,.dir=6,.alt=10};
  tx=parkedX101(0);ty=ap%12*8+6;center(tx,ty);sound=FX_PLANE;
 }
}
static int dial76(int i,int value){return 5*i+value/52;}
static void airView(void){
 if(jet.screen==2){
  clear(0,1);clear(18,2);pair(0,0,"ALT ",jet.alt);pair(8,0,"GAS ",JOBS.fuel);pair(16,0,"TANK ",JOBS.tank);
  text(25,0,jet.spray?"SPRAY":"");
  text(0,18,UD LR ":FLY L:DN R:UP");
  text(0,19,airportAt(tx/8*12+ty/8)?"B:LAND  A:SPRAY":"B:NEED AIRPORT  A:SPRAY");
  return;
 }
 clear(0,20);head("AIRPLANE");
   for(int i=0;i<3;i++){
    airDirty80=1;
    for(int j=0;j<24;j++)view[((i?3+i*5:2)+j/6)*32+12+j%6]=664+24*i+j;
    for(int j=0;j<20;j++){

     view[(2+i*4+j/5)*32+23+j%5]=796+20*i+j;
    }
   }
   for(int j=0;j<20;j++)view[(14+j/5)*32+23+j%5]=856+j;
   if(alert)text(1,19,msg[alert]);
   else if(jet.row==1)text(0,19,UD ":ITEM " LR ":SPRAY B:BACK A:OK");
   else text(0,19,UD ":ITEM B:BACK A:OK");
}
