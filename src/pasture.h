// Directions N, NE, E ... NW. Animal PRNG streams are isolated from crop and weather rolls.
#ifndef HOSTCHECK
__attribute__((section(".fast")))
#endif
static u8 creatures[9216],feedGrid[9216];
static u8 inStep;
static int animalAt(int x,int y){
 if(inStep)return creatures[x*96+y]-1;
 for(int j=0;j<H.size;j++)if(AN(j).x==x&&AN(j).y==y)return j;
 return -1;
}
static int stationAt(int x,int y){
 if(inStep)return feedGrid[x*96+y]-1;
 for(int j=0;j<96;j++){
  Supply*s=H.feeders+j;
  if(s->x==x&&(s->ytype&127)==y&&(s->qty||s->x||s->ytype))return j;
 }
 return -1;
}
static int stallTaken(int b,int j){
 if(D(b)[0]<68)return 0;
 int i=animalAt(D(b)[1]+j/3,D(b)[2]+j%3);
 // Preset animals can occupy a stall before their first simulation step.
 return i>=0;
}
static int nextHeading(void){
 unsigned v=H.random;
 for(int i=0;i<8;i++)v=(v>>1)|((((v>>1)^(v>>2))&1)<<15);
 return H.random=v;
}
static int changeHeading(void){
 unsigned v=H.turn;return H.turn=(v>>1)^((v&1)?0x3500:0);
}
static const int stepX[]={0,1,1,1,0,-1,-1,-1},stepY[]={-1,-1,0,1,1,1,0,-1};
static int heading(int dx,int dy){
 for(int i=0;i<8;i++)if(stepX[i]==(dx>0)-(dx<0)&&stepY[i]==(dy>0)-(dy<0))return i;
 return 0;
}
static int cropAt(int x,int y){
 for(int i=0;i<E.fields;i++)if((unsigned)(x-FIELD54(i)[0])<8&&(unsigned)(y-FIELD54(i)[1])<8)return i;
 return -1;
}
static int stripCrop(int x,int y,int points){
 int i=cropAt(x,y);if(i<0)return 0;
 Plot*p=&PLOT54(i);int dx=x-FIELD54(i)[0],dy=y-FIELD54(i)[1];
 int v=p->tile?p->tile:baseAt(x*96+y);
 if(v<680||v>840||(dx<2&&dy<2&&p->f[1])||(points==1024&&biology[G(p->crop)][2]))return 0;
 u8*row0=&BARE54(i)[dy];if(*row0&(1<<dx))return 0;
 *row0|=1<<dx;p->f[12]=clip(p->f[12]+points,65535);return 1;
}
static void breakFence(Animal*a,int x,int y){
 if(a->food<=foodLimit[a->sp]/2&&a->drink<=drinkLimit[a->sp]/2)return;
 int p=x*96+y;
 if(H.links>=48||switchTile(p)||kind(p)!=3||(changeHeading()&127)!=5)return;
 u8*t=H.switches[H.links++];t[0]=x;t[1]=y;t[2]=192;
}
static int walkable(int x,int y){
 if((unsigned)x>=96||(unsigned)y>=96)return 0;
 int p=x*96+y,k=kind(p);
 int gate=switchTile(p);
 if(gate){if(gate!=189&&gate!=191&&gate!=192&&gate!=193)return 0;}
 else if(k==3||k==4)return 0;
 if(vehicleHere(x,y,-1)>=0||waterAt(x,y)>=0)return 0;
 if(!gate&&!k&&!reclaimed(p)&&cropAt(x,y)<0){
  int v=baseAt(p);
  if(!((v>=15&&v<=30)||(v>=131&&v<=146)||(v>=535&&v<=538)||(v>=680&&v<=840)||
      v==12||v==36||v==175||v==176||v==189||v==191||v==192||v==193))return 0;
 }
 if(animalAt(x,y)>=0||((E.stores>nstore[N]||E.capacity>siloMax[N]||E.pad||(JOBS.pad&3)||E.fields!=count[N])&&occupied(x,y)&&cropAt(x,y)<0))return 0;
 int i=stationAt(x,y);
 return i<0||H.feeders[i].ytype<128;
}
static void addAnimal(int x,int y,int sp){
 Animal*a=&AN(H.size);H.size++;
 *a=(Animal){0,x,y,sp,nextHeading()&7,1,0,0,255,(changeHeading()&1)*2,0};
}
static int barnAt(int x,int y){
 for(int b=0;b<E.stores;b++)if(!LOST(b)&&D(b)[0]>=68&&inside(x,y,D(b)[1],D(b)[2],D(b)[0]==69?4:3,3))return b;
 return -1;
}
static void enterBarn(Animal*a,int b){
 for(int j=0;j<D(b)[3];j++)if(freecell(b,j)){
  a->x=D(b)[1]+j/3;a->y=D(b)[2]+j%3;a->flags|=4;
  a->food=a->drink=0;a->health=clip(a->health+30,255);return;
 }
}
static int dist2(int x,int y){return x*x+y*y;}
static void impact54(int x,int y){
 int j=animalAt(x,y);if(j<0||(AN(j).flags&12))return;
 AN(j).flags|=8;sound=FX_SMACK;
}
// DOS 0x135F8. Only cows and sheep consume a random bit for a variant.
static void livestockSound103(int sp){
 _Static_assert(FX_COW2==FX_COW1+1&&FX_SHEEP2==FX_SHEEP1+1,"livestock variant order");
 int fx=voices[sp];
 if(sp==1||sp==3)fx+=nextHeading()&1;
 sound=fx;
}
static void stepAnimal(Animal*a,int cx,int cy){
 if(a->flags&8){a->flags&=~8;livestockSound103(a->sp);return;} // DOS 0x11C3C
 int sp=a->sp,x=a->x,y=a->y,h=a->h;
 if(a->flags&4){
  int b=barnAt(x,y);
  if(b<0){a->flags&=~4;return;}
  if(a->drink){a->food=a->drink=0;a->health=clip(a->health+30,255);}
  if((nextHeading()&7)==5)for(int k=0;k<3;k++){
   int u=D(b)[1]-1,v=D(b)[2]+k;
   if(walkable(u,v)){a->flags&=~4;a->x=u;a->y=v;break;}
  }
  return;
 }
 if(a->walk){a->walk--;h=nextHeading()&7;}
 else if(a->drink>drinkLimit[sp]/16||a->food>foodLimit[sp]/16){
  int hay=a->drink<=drinkLimit[sp]/16,best=30000;
  for(int i=0;i<96;i++){
   Supply*s=H.feeders+i;
   if(!s->qty||(s->ytype>>7)!=hay)continue;
   int u=s->x,v=s->ytype&127,d=dist2(u-x,v-y);
   if(d<best){best=d;cx=u;cy=v;}
  }
  if(!hay)for(int j=0;j<E.stores;j++)if(!LOST(j)&&D(j)[0]>=68){
   int u=D(j)[1],v=D(j)[2],d=dist2(x-u,y-v);
   if(d<best){best=d;cx=u;cy=v;}
  }
  if(best<30000)h=(heading(cx-x,cy-y)+((changeHeading()&15)==(hay?6:3)))&7;
  else if(hay){
   for(int i=0;i<E.fields;i++){
    int u=FIELD54(i)[0],v=FIELD54(i)[1],d=dist2(x-u,y-v);
    if(d<best){best=d;cx=u;cy=v;}
   }
   cx+=2+(nextHeading()&7);cy+=2+(nextHeading()&7);h=heading(cx-x,cy-y);
  }
 }else if(mode==MAP&&dist2(x-tx,y-ty)<50)h=(heading(tx-x,ty-y)+4)&7;
 else if(dist2(x-cx,y-cy)>40&&(nextHeading()&7)<4)h=heading(cx-x,cy-y);
 int u=x+stepX[h],v=y+stepY[h];a->h=h;
 if((unsigned)u>=96||(unsigned)v>=96)a->h=heading(cx-x,cy-y);
 else if(walkable(u,v)){a->x=u;a->y=v;if(stripCrop(u,v,1024))a->food=0;}
 else{
  int b=barnAt(u,v);
  if(b>=0){enterBarn(a,b);return;}
  breakFence(a,u,v);a->walk=8;a->h=(h+changeHeading())&7;
 }
 if(!a->food&&!a->drink)return;
 for(int dx=-2;dx<=2;dx++)for(int dy=-2;dy<=2;dy++){
  if((unsigned)(a->x+dx)>=96||(unsigned)(a->y+dy)>=96)continue;
  int i=feedGrid[(a->x+dx)*96+a->y+dy]-1;
  if(i<0)continue;
  Supply*s=H.feeders+i;
  if(!s->qty||(unsigned)(s->x-a->x+2)>4||(unsigned)((s->ytype&127)-a->y+2)>4)continue;
  u8*need=s->ytype>=128?&a->food:&a->drink;
  if(!*need)continue;
  s->qty=s->qty>*need?s->qty-*need:0;*need=0;
  if(!s->qty&&s->ytype>=128){feedGrid[s->x*96+(s->ytype&127)]=0;s->x=s->ytype=0;}
 }
 if(a->health&&a->food>foodLimit[sp]/2)a->health--;
 if(a->health&&a->drink>drinkLimit[sp]/2&&a->drink<drinkLimit[sp])a->health--;
}
static void loseAnimal(int j){
 H.size--;AN(j)=AN(H.size);if(H.lost<255)H.lost++;
}
static void streetStep(void);
static void animalSteps(int count0){
 for(int j=0;j<count0;j++)streetStep();
 if(!H.size||count0<=0)return;
 for(int i=0;i<96;i++){
  Supply*r=H.feeders+i;
  if(r->qty||r->x||r->ytype)feedGrid[r->x*96+(r->ytype&127)]=i+1;
 }
 inStep=1;
 int sx[4]={0},sy[4]={0},num[4]={0};
 for(int j=0;j<H.size;j++){
  Animal*a=&AN(j);int s=a->sp;creatures[a->x*96+a->y]=j+1;sx[s]+=a->x;sy[s]+=a->y;num[s]++;
 }
 for(int i=0;i<4;i++)if(num[i]){sx[i]=divide(sx[i],num[i]);sy[i]=divide(sy[i],num[i]);}
 while(count0--)for(int j=0;j<H.size;j++){
  Animal*a=&AN(j);int s=a->sp;
  creatures[a->x*96+a->y]=0;
  stepAnimal(a,sx[s],sy[s]);
  if(!(a->flags&4)&&(a->drink>drinkLimit[s]||a->food>foodLimit[s]))loseAnimal(j--);
  else creatures[a->x*96+a->y]=j+1;
 }
 for(int j=0;j<H.size;j++)creatures[AN(j).x*96+AN(j).y]=0;
 for(int j=0;j<96;j++){Supply*r=H.feeders+j;feedGrid[r->x*96+(r->ytype&127)]=0;}
 inStep=0;
}
static void towerDay(void){
 for(int i=0;i<H.siteN;i++)if(H.sites[i][0]==16){
  int x=H.sites[i][1],y=H.sites[i][2];
  for(int h=0;h<8;h+=2){
   int u=x+stepX[h],v=y+stepY[h],p=u*96+v;
   if((unsigned)u<96&&(unsigned)v<96&&ditch(p)&&flooded(p)&&!switchTile(p)){
    H.level[i]=clip(H.level[i]+50,255);break;
   }
  }
 }
 if(L.day==6)for(int j=0;j<96;j++){
  Supply*r=H.feeders+j;
  if(r->qty||r->ytype>=128||(!r->x&&!r->ytype))continue;
  int drawn=0;
  for(int k=0;k<32&&drawn<64;k++)if(H.order[k]){
   int i=H.order[k]-1;drawn+=H.level[i];H.level[i]=0;
  }
  r->qty=2*clip(drawn,64);
 }
}
static void herdDay(void){
 towerDay();
 if(L.day&1)return; // Zero-based days 0,2,4,6 = displayed days 1,3,5,7.
 int temp=todayTemp();
 for(int j=H.size-1;j>=0;j--){
  Animal*a=&AN(j);int s=a->sp;
  if(!(a->flags&4)&&(temp<32||temp>95))a->health=clip(a->health-5,255);
  a->food=clip(a->food+foodStep[s],255);a->drink=clip(a->drink+drinkStep[s],255);
  if(L.day!=6)continue;
  if((changeHeading()&127)==75)livestockSound103(s); // DOS 0xC16B
  if(++a->age>lifeWeeks[s]){loseAnimal(j);continue;}
  if((a->flags&3)==3&&++a->preg>gestation[s]){
   a->flags&=~1;a->preg=0;
   if(H.size<255)for(int k=0;k<9;k++){
    int u=a->x+k%3-1,v=a->y+k/3-1;
    if(walkable(u,v)){addAnimal(u,v,s);if(H.births<255)H.births++;break;}
   }
  }
  if((NOW&3)==3&&(a->flags&3)==2&&a->age>adultWeeks[s]&&a->health>110){a->flags|=1;a->preg=0;}
 }
}
static int freeStation(void){
 for(int i=0;i<96;i++){
  Supply*s=H.feeders+i;
  if(!s->qty&&!s->x&&!s->ytype)return i;
 }
 return -1;
}
static int deliverPrice(void){return delivery<=4?P(16+delivery):supplyCost[N][delivery-5];}
static const char* deliveryError(void){
 if(delivery<=4?H.size>=255:freeStation()<0)return "FULL";
 if(!ground(tx*96+ty)||kind(tx*96+ty)||!walkable(tx,ty))return "BLOCKED";
 if(F.cash<(u32)deliverPrice())return "NO CASH";
 return 0;
}
static int engineering;
static int switchResult(int v,int t){
 if(t==5){
  if(v==177||v==178)return 188+2*(v-177);
  if(v>=188&&v<=191)return v^1;
 }else{
  if(v==87||v==88||v==98||v==99)return v==87||v==98?124:122;
  if(v>=122&&v<=125)return v^1;
 }
 return 0;
}
static const char* siteError(void){
 if( engineering<14){
  if(!switchResult(workTile(tx,ty),engineering)||animalAt(tx,ty)>=0)return "BLOCKED";
  return 0;
 }
 if(H.siteN>=32)return "FULL";
 int w=engineering==15?2:1;
 for(int i=0;i<w;i++)for(int j=0;j<w;j++){
  int x=tx+i,y=ty+j,p=x*96+y;
  if(x>=96||y>=96||!ground(p)||kind(p))return "BLOCKED";
 }
 if(engineering==14){
  for(int x=tx-1;x<=tx+1;x++)for(int y=ty-1;y<=ty+1;y++)
   if((unsigned)x<96&&(unsigned)y<96&&wetCell(x*96+y))return 0;
  return "NEED WATER";
 }
 return 0;
}
static int sitePrice(void){
 return engineering>=14?P(engineering):switchTile(tx*96+ty)?0:supplyCost[N][engineering==5?2:3];
}
// Reuse a changed tile slot when switching an existing fixture.
static int setSwitch106(int tile,int cost){
 int i=0;
 while(i<H.links&&(H.switches[i][0]!=tx||H.switches[i][1]!=ty))i++;
 if(i>=48){alert=5;return 0;}
 if(cost&&!debit(cost)){alert=6;return 0;}
 H.switches[i][0]=tx;H.switches[i][1]=ty;H.switches[i][2]=tile;
 if(i==H.links)H.links++;
 return 1;
}
// DOS handles installed valves before MOVE or EXAMINE. Gates use GATE.
static int toggleValve106(void){
 int v=switchTile(tx*96+ty);
 if((unsigned)(v-122)>=4||workTile(tx,ty)!=v)return 0;
 if(setSwitch106(v^1,0)){flow();sound=FX_PLOPTOOL;}
 return 1;
}
// MOVE can operate an installed gate, but cannot convert a fence into one.
static int handGate112(void){
 int v=switchTile(tx*96+ty);
 if((unsigned)(v-188)>=4||workTile(tx,ty)!=v)return 0;
 if(animalAt(tx,ty)>=0||vehicleHere(tx,ty,-1)>=0){alert=13;sound=FX_UHOH;return 1;}
 if(setSwitch106(v^1,0))sound=FX_PLOPTOOL;
 return 1;
}
static void engineeringKey(int k,int d){
 if(k&2){
  if(engineering<14)mode=EDITBAR;
  else mode=CATALOG;
  engineering=0;return;
 }
 seek(tx+!!(k&16)-!!(k&32),ty+d);
 if(!(k&1))return;
 if(engineering<14)sound=FX_UHOH;
 if(siteError())return;
 int cost=sitePrice();
 if(engineering<14){
  if(!setSwitch106(switchResult(workTile(tx,ty),engineering),cost))return;
 }else{
  if(!debit(cost)){alert=6;return;}
  F.bought[engineering]++;int i=H.siteN++;H.sites[i][0]=engineering;H.sites[i][1]=tx;H.sites[i][2]=ty;
  if(engineering==16)for(int k=0;k<32;k++)if(!H.order[k]){H.order[k]=i+1;break;}
 }
 EXTRA.ledger[0][9]+=cost;if(engineering!=5)flow();
 sound=FX_PLOPTOOL;alert=15;engineering=0;
}
static void engineeringView(void){
 int y=ty-Y>10?0:18;clear(y,2);
 text(0,y,engineering==5?"GATE":engineering==7?"VALVE":label[engineering]);money(13,y,sitePrice());
 const char*err=siteError();if(err)text(20,y,err);else if(alert)text(20,y,"CHECK COST");
 text(0,y+1,"D-PAD:MOVE B:BACK A:APPLY");
}
#include "fleet.h"
#include "moving.h"
// MOVE refers to a live cargo slot, animal index or vehicle index. Defer
// simulation ticks while it is held so callbacks cannot reassign that slot.
// No change to the selected speed or the elapsed part of the current day.
static inline int holdingMove105(void){
 return (delivery==7&&held54)||(delivery>=8&&delivery!=BUY_STORE101);
}
// An outdoor purchase debits only after every tile is clear. The initial
// truck, trailer and harvester point north and occupy the next tile below.
static void buyOutside102(int id){
 if(id>=7){alert=5;return;}
 if(F.cash<P(id)){alert=6;return;}
 for(int j=0;j<1+(id>=4);j++){
  int y=ty+j,p=tx*96+y;
  if(y>=96||workers91(-1,p)){alert=13;return;}
  if((unsigned)(workTile(tx,y)-150)<=23){
   if(owner(tx/8*12+y/8)!=1||weatherTile(p)||wetCell(p)||stationAt(tx,y)>=0||
      occupied(tx,y)||animalAt(tx,y)>=0||vehicleHere(tx,y,-1)>=0){alert=13;return;}
  }else if(!ground(p)||workAt(p)){alert=13;return;}
 }
 int k=0;while(k<yardCount102&&yard102[k].item)k++;
 if(k==YARD_CAP102||equipmentFull102()){alert=5;return;}
 recordPurchase102(id);
 if(k==yardCount102)yardCount102++;
 yard102[k]=(YardRig102){.car={tx,ty,0,tx,ty,{0},0},.item=id+1};
 alert=7;sound=FX_PLOPITEM;
}
static void deliveryKey(int k,int d){
 if(delivery==BUY_STORE101){
  if(k&2){delivery=0;mode=CATALOG;return;}
  seek(tx+!!(k&16)-!!(k&32),ty+d);
  if(!(k&1))return;
  sound=owner(tx/8*12+ty/8)==1?FX_UHOH:0;
  int b=hitDepot();
  if(b<0){buyOutside102(product());return;}
  int j=cell54(b);
  if(j<0||!space(b,j,product())){
   for(j=0;j<D(b)[3]&&!space(b,j,product());j++);
   if(j>=D(b)[3]){alert=5;return;}
  }
  buy(b,j);return;
 }
 if(k&2){
  if(held54||holdingAnimal()){held54=0;delivery=7;return;}
  mode=delivery<=4?CATALOG:EDITBAR;delivery=0;return;
 }
 seek(tx+!!(k&16)-!!(k&32),ty+d);
 if(delivery>=7){
  if(!(k&1))return;
  if(delivery>=300){
   int i=delivery-300;Vehicle*v=&CAR(i);
   if(driveCost(i,tx,ty,v->h)<20000){
    for(int z=0;z<6;z+=2){v->hist[z]=v->x;v->hist[z+1]=v->y;}
    v->pad=0;v->toX=tx;v->toY=ty;delivery=0;
   }
  }else if(delivery==7){
   sound=0;if(!held54&&(toggleValve106()||handGate112()))return;
   if(moveCargo54())return;
   int car=vehicleHere(tx,ty,-1);if(car>=0){delivery=300+car;return;}
   int i=animalAt(tx,ty);if(i>=0&&!(AN(i).flags&4))delivery=i+8;else alert=12;
  }else if(walkable(tx,ty)){
   Animal*a=&AN(delivery-8);
   a->x=tx;a->y=ty;a->flags&=~4;delivery=7;sound=FX_PLOPITEM;
  }
  return;
 }
 if(!(k&1))return;
 sound=delivery<=4&&owner(tx/8*12+ty/8)!=1?0:FX_UHOH;
 if(deliveryError()||!debit(deliverPrice()))return;
 if(delivery<=4){BOOK81.animals+=deliverPrice();addAnimal(tx,ty,delivery-1);sound=FX_PLOPITEM;}
 else{H.feeders[freeStation()]=(Supply){delivery==5?512:256,tx,ty+(delivery==5?128:0)};sound=FX_PLOPITEM;}
 // DOS keeps both supply tools selected after each placement.
 if(delivery<=4&&!repeatBuy72)delivery=0;
 alert=7;
}
static void deliveryView(void){
 int y=ty-Y>10?0:18;clear(y,2);
 if(delivery==BUY_STORE101){
  if(alert&&alert!=7)text(0,y,msg[alert]);
  else{text(0,y,item(product()));dollars79(20,y,P(product()));}
  dollars79(30,y,F.cash);text(0,y+1,"D-PAD:MOVE B:BACK A:BUY");return;
 }
 if(delivery>=7){
  if(delivery>=300){
   int i=delivery-300;int t=TYPE(i);
   text(0,y,label[t==7?6:t]);pair(14,y,"WEAR ",carWear102(i));
   if(driveCost(i,tx,ty,CAR(i).h)>=20000)text(23,y,"BLOCK");
   text(0,y+1,"B:CANCEL A:DRIVE");return;
  }
  if(delivery==7){
   int b=hitDepot(),s=stationAt(tx,ty),a=b<0?-1:animalAt(tx,ty);if(alert)text(0,y,msg[alert]);
   else if(held54>=501)text(0,y,item(24+LOT54(held54-501)));
   else if(held54>=401)text(0,y,"CHOOSE A DESTINATION.");
   else if(held54)text(0,y,item(bin54((held54-1)/12,(held54-1)%12)-1));
   else if((unsigned)(switchTile(tx*96+ty)-122)<4)text(0,y,"DITCH VALVE");
   else if((unsigned)(switchTile(tx*96+ty)-188)<4)text(0,y,"GATE");
   else if(s>=0)text(0,y,H.feeders[s].ytype&128?"HAY":"TROUGH");
   else if(a>=0)text(0,y,label[17+AN(a).sp]);
   else if(b>=0){int id=bin54(b,cell54(b));text(0,y,id&&id<=41?item(id-1):"EMPTY");}
   else text(0,y,"MOVE");
   text(0,y+1,held54?"B:CANCEL A:PLACE":
    ((unsigned)(switchTile(tx*96+ty)-122)<4||(unsigned)(switchTile(tx*96+ty)-188)<4)?"B:BACK A:TOGGLE":"B:BACK A:PICK UP");return;
  }
  text(0,y,delivery==7?"MOVE":label[17+AN(delivery-8).sp]);
  if(delivery>=8&&!walkable(tx,ty))text(18,y,"BLOCKED");
  text(0,y+1,delivery==7?"B:CANCEL A:ANIMAL OR MACHINE":"B:CANCEL A:PLACE");return;
 }
 text(0,y,delivery<=4?label[16+delivery]:delivery==5?"HAY":"TROUGH");money(12,y,deliverPrice());
 const char*err=deliveryError();if(err)text(21,y,err);
 text(0,y+1,"D-PAD:MOVE  B:CANCEL A:BUY");
}
static void drawStations(int ox,int oy,int base,int rows){
 for(int i=0;i<H.siteN;i++){
  if(originalSite101(i))continue;
  int x=H.sites[i][1]-ox,y=H.sites[i][2]-oy;
  if((unsigned)x<30&&(unsigned)y<(unsigned)rows&&H.sites[i][0]!=15)
   view[(y+base)*32+x]=H.sites[i][0]==14?120+(L.day&1):481;
 }
 for(int j=0;j<96;j++){
  Supply*s=H.feeders+j;int x=s->x-ox,y=s->ytype-oy;
  if((s->qty||s->x||s->ytype)&&(unsigned)x<30&&(unsigned)y<(unsigned)rows)view[(y+base)*32+x]=s->qty?176:175;
 }
}
