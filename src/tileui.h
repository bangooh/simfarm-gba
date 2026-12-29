static int tx,ty,pauseRow,target,pauseOrigin;
// mx72/my72 are the proposed EDIT pointer coordinates, or a PROPERTY
// location. Only navigation layers preview a different camera origin.
static int atlasOriginX104(void){return atlasFocus98&&layer72!=1?clip(mx72-(tx-X),66):X;}
static int atlasOriginY104(void){return atlasFocus98&&layer72!=1?clip(my72-(ty-Y),76):Y;}
#include "estate.h"
#include "works.h"
static void panel(int x,int y,int w,int h){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)view[(y+j)*32+x+i]=880;
}

static const char *const ratesText[]={"STOP","SLOW","NORMAL","FAST","ULTRA"};
static void seek(int x,int y){
 tx=clip(x,95);ty=clip(y,95);
 if(EXTRA.options&8){if(tx<X||tx>=X+30||ty<Y||ty>=Y+20)center(tx,ty);return;}
 if(tx-X<4)X=clip(tx-4,66);
 if(tx-X>25)X=clip(tx-25,66);
 if(ty-Y<3)Y=clip(ty-3,76);
 if(ty-Y>15)Y=clip(ty-15,76);
}
#include "pasture.h"
#include "danger.h"
#include "finance.h"
#include "contest.h"
#include "street.h"
#include "assets.h"
static void homeField(void){if(!E.fields){seek(HOMESITE/12*8+4,HOMESITE%12*8+4);return;}seek(FIELD54(I)[0]+4,FIELD54(I)[1]+4);}
static int hitField(void){
 for(int j=0;j<E.fields;j++){
  const u8 *p=FIELD54(j);
  if((unsigned)(tx-p[0])<8&&(unsigned)(ty-p[1])<8)return j;
 }
 return -1;
}
static int hitDepot(void){
 for(int i=0;i<E.stores;i++){
  int w=D(i)[0]==69?4:3,h=D(i)[0]==66?2:3;
  if(!LOST(i)&&(unsigned)(tx-D(i)[1])<(unsigned)w&&(unsigned)(ty-D(i)[2])<(unsigned)h)return i;
 }
 return -1;
}
static int hitSilo(void){
 for(int i=0;i<E.capacity;i++){
  int x=SILO54(i)[0],y=SILO54(i)[1];
  int size=lotSize(i);
  if(!BROKEN54(i)&&(unsigned)(tx-x)<(unsigned)size&&(unsigned)(ty-y)<(unsigned)size)return i;
 }
 return -1;
}
static int popupPick;
static void desktop(void);
#include "place.h"
static int parkedPlane101(void);
static void inspectTile(void){
 if(!target&&parkedPlane101())return;
 int animal=animalAt(tx,ty),j=(!target&&animal>=0)?-1:hitField();
 if(j>=0){
  I=j;week=NOW;cursor=0;if(target){target=0;alert=requestCare103(I,popupPick+1)?18:17;return;}
  pick=armed111=fieldTool72=0;actions72=TOOLS101;cmd72=2;mode=FIELD;
  target=0;return;
 }
 if(target){alert=11;return;}
 int site=waterAt(tx,ty);
 int p=tx*96+ty,t=workTile(tx,ty),w=kind(p),car=vehicleHere(tx,ty,-1),s=stationAt(tx,ty);
 // Alltiles.btl contains the DOS EXAMINE portraits. Most outdoor tiles
 // use the farmer. Never expand a scenario-specific BG slot as ROM art.
 pic72=74;inspectId72=0;examTile72=(unsigned)t<880?t:21;
 int depot=hitDepot(),silo=hitSilo();
 if(depot>=0){
  inspectId72=92;inspectIndex101=depot;pic72=D(depot)[0]<=67?43:44;
 }else if(silo>=0){
  inspectId72=93;inspectIndex101=silo;pic72=42;
 }else if(animal>=0){
  static const u8 ids[]={30,32,28,26};
  inspectId72=94;inspectIndex101=animal;pic72=ids[AN(animal).sp];
 }else if(site>=0){
  static const u8 photos[]={51,45,50};
  int id=H.sites[site][0]-14;
  if((unsigned)id>=3)return;
  inspectId72=89+id;pic72=photos[id];
 }
 else if(car>=0){static const u8 ids[]={40,42,44,50,52,54,72,72},photos[]={34,35,36,37,38,39,40,40};int type=TYPE(car)&7;inspectId72=ids[type];pic72=photos[type];}
 else if(s>=0)inspectId72=H.feeders[s].ytype&128?81:79;
 else if(parcelIndex(tx,ty)==HOMESITE&&inside(tx,ty,8*(tx/8)+1,8*(ty/8)+1,3,3)){inspectId72=12;pic72=67;}
 else if((unsigned)(switchTile(p)-188)<4)inspectId72=80;
 else if((unsigned)(switchTile(p)-122)<4)inspectId72=56;
 else if(t==172||bridgeAt(p))inspectId72=88;
 else if(w==4)inspectId72=flooded(p)?84:83;
 else if(w==3)inspectId72=3;
 else if(w==1||w==2)inspectId72=w==1?5:4;
 else if(treeAt(tx,ty))inspectId72=38;
 else if(rock101(p)&&t==naturalTile(p,baseAt(p)))inspectId72=15;
 else if((unsigned)(t-39)<30)inspectId72=1;
 else if((unsigned)(t-15)>=17&&t!=36){alert=12;return;}
 mode=EXAM72;
}
#include "desktop.h"
#include "flight.h"
#include "catalog.h"
#include "edit.h"
static void mapKey(int k,int d){
 if((k&10)||(!delivery&&!blueprint))repeatBuy72=0;
 if(JOBS.vote){townKey(k,d?d:(k&16?1:k&32?-1:0));return;}
 if(JOBS.loanLost&&!lossDismiss){if(k&1)title90=2;if(k&2)lossDismiss=1;return;}
 if(k&256){running=wrap(running+1,5);elapsed=0;return;}
 if(engineering){engineeringKey(k,d);return;}
 if(delivery){deliveryKey(k,d);return;}
 if(blueprint){placeKey(k,d);return;}
 if(k&8){tool=drag=target=0;desktop();return;}
 if(k&2){if(drag)drag=0;else if(tool)tool=0;else if(target)target=0;else{mode=EDITBAR;editPick=1;sound=FX_CLICK;}return;}
 seek(tx+!!(k&16)-!!(k&32),ty+d);
 if(k&1){if(tool)buildKey();else if(target||!toggleValve106())inspectTile();}
}
// Select the pointer by the active tool, never the last menu highlight.
static int editCursor101(void){
 if(mode!=MAP||jet.screen)return 0;
 if(target)return 3;
 if(delivery==BUY_STORE101)return 4;
 // Hand-carried items and animals use separate selection states.
 if((delivery==7&&held54)||holdingAnimal())return 5;
 if(delivery>=7)return 1;
 if(tool||blueprint||engineering||delivery)return 2;
 return 0;
}
static void mapView(void){
 if(JOBS.vote){townView();return;}
 if(JOBS.loanLost&&!lossDismiss){panel(2,6,26,6);text(4,7,"FARM INSOLVENT");text(4,10,"B:REVIEW A:NEW GAME");return;}
 if(engineering){engineeringView();return;}
 if(delivery){deliveryView();return;}
 if(blueprint){projectView();return;}
 int y=ty-Y;
 if(!tool&&(ui||target||alert||mode!=MAP))playHUD();
 if(mode==CHOICE)popupView();
 if(inForecast())forecastRows();
 if(inWeatherPopup())weatherPopup();
 if(!tool)return;
 int line=y>=17?0:18;
 if(tool){
  if(drag)for(int i=0;i<30;i++)for(int j=0;j<20;j++){
   int p=(X+i)*96+Y+j;
   if(edge(X+i,Y+j)&&kind(p)!=tool&&!canLay(p))text(i,j,"X");
  }
  workHUD(line);return;
 }
}
