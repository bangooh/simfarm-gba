#define UD "[]"
#define LR "@_"
#define DOWN "]"
#define UP "["
#include "rom.h"
#include "db.h"
#include "crop_files90.h"
#include "worlddata.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef struct {u32 cash;u8 bought[41],bin[24][12],x,y,field;u16 plan[16],deal[16];} Farm;
#include "audio.h"
#include "state.h"
static Save state;
static u16 view[640],menuGround[640];
static int menuCached,creditPage78,examCached96,creditElapsed102;

typedef struct {u8 x,y,w,h;} Ring78;
static Ring78 rings78[5];
static int nr78;
static void ring78(int x,int y,int w,int h){
 if(nr78<5&&x>=0&&y>=0&&(w==5||w>=8)&&h>=8&&x+w<=240&&y+h<=160)rings78[nr78++]=(Ring78){x,y,w,h};
}
static void line78(int x,int y,int end){ring78(8*x+2,y*8-1,8*(end-x)-4,9);}

static int mode,part,row,card,alert,ui,sound;
#define N state.map
#include "accounts81.h"
#define F state.f[N]
#define X F.x
#define Y F.y
#define I F.field
#define G(i) LOCAL.active[i]
#define D(i) SPLIT((&state),N,i,estate,store,24)
#define P(i) ((i)>=25?L.seed[(i)-25]:stock[N][i][1])
#define Q(i) ((EXTRA.fresh?0:stock[N][i][0])+F.bought[i]-L.consumed[i])
static const u8 home[]={35,21,61,48,25,19,21,20,17,30,35,24,43,24,65,40};
enum {MAP,FIELD=2,LOAD=9,MARKET=14,SILOS=19,REPORT=21,WEATHER,PAUSE,CATALOG=28,ATLAS,LEDGER,BANK,EDITBAR,CHOICE,EXPERT,REMODEL,EXAM72,ABOUT77,LOGO77};
static int actions72,cmd72,armed111;
static int layer72,mx72,my72,dirty72,mapHelp72,fieldTool72,inspectId72,inspectIndex101,pic72,event72,examTile72,repeatBuy72,bankDigit72;
static int atlasFocus98; // 0 selects the map type, 1 moves the EDIT frame or a PROPERTY parcel.
static int auto75,due75[8],voteTicks75;
static u8 townRandom75;
static int houseNotice,houseClock;
static const char *const msg[]={"","SAVED","SAVE ERROR","LOADED","NO VALID SAVE","NO STORAGE SPACE",DOS_FUNDS_LOW,"PURCHASED","NO SHEDS OR BARNS","CHOOSE A FREE SLOT","CHECK STORAGE","SELECT A FIELD","NO OBJECT HERE","BLOCKED","EXISTS","BUILT","FIELD REMOVED","NOT AVAILABLE","SPRAY QUEUED","TORNADO","LOCUSTS","DROUGHT","FLOOD","FROST","WINDSTORM","LAND SOLD","FARM RESET","NEW FARM","LANDED","DUSTER LOST","OTHER CROP DATA"};
#include "local.h"
#ifdef HOSTCHECK
#define SAVEFAST91
#else
#define SAVEFAST91 __attribute__((section(".savecode"),noinline))
#endif
static __attribute__((noinline)) int validJob102(const Job*j){
 return j->lead.h<=7&&j->truck.h<=7&&j->tool.h<=7&&j->stage<=7&&j->kind<=5&&j->step<=80&&j->bin<=SILO_CAP&&
  (j->lead.ref<=LEASE_ID||isYard102(j->lead.ref))&&(j->tool.ref<=LEASE_ID||isYard102(j->tool.ref))&&
  (j->truck.ref<=LEASE_ID||isYard102(j->truck.ref));
}
static SAVEFAST91 int valid(const Save*s){
 if(s->magic!=V81||!validLocal(s)||s->map>=8||!validFleet(s))return 0;
 for(int i=0;i<8;i++)for(int j=0;j<STORE_CAP;j++)for(int k=0;k<12;k++)if(SPLIT(s,i,j,f,bin,24)[k]>41)return 0;
 for(int i=0;i<8;i++)if(s->f[i].x>66||s->f[i].y>76||(s->estate[i].fields?s->f[i].field>=s->estate[i].fields:s->f[i].field!=0))return 0;
 for(int m=0;m<8;m++){
  for(int i=0;i<FIELD_CAP;i++){
   const Job*j=&PICK54(s,m,i,work,jobs);
   if(!validJob102(j))return 0;
  }
  const Addon*a=s->addon+m;
  if(s->sim[m].now>=48||s->sim[m].profile>=5||s->sim[m].day>=7||s->sim[m].wet>12)return 0; if(!a->courier.ref&&a->phase>1)return 0;
  if(a->notice>42||a->fresh>1||a->house>143||a->hub0>143||(a->fresh&&!s->work[m].seed0))return 0;
  if(a->source>=MACHINE_CAP||a->dest>=MACHINE_CAP||a->phase>4||a->courier.ref>LEASE_ID||a->courier.h>7||a->courier.x>95||a->courier.y>95||a->barrel>25)return 0;
  if(a->second>1||a->chemical>2||a->parked>144||a->temp>5)return 0;
  for(int j=0;j<FIELD_CAP;j++){
   if(j<16&&a->wreck[j]>9216)return 0;
   for(int k=0;k<15;k++)if((SPLIT(s,m,j,addon,later,24)[k]&~4096)>=3840)return 0;
  }
  if(s->work[m].hangar>144||s->work[m].chemical>2||(s->work[m].climate>8&&(s->work[m].climate&192)!=128)||s->work[m].flags>3||s->work[m].vote>4||s->work[m].assigned>144)return 0;
  for(int j=0;j<144;j++){int v=s->work[m].zone[j];if(v&&v<254&&(v>239||((v-1)&15)==15))return 0;}
  if(!validPasture(&s->pastures[m],a,&s->more[m]))return 0;
  for(int k=0;k<MACHINE_CAP;k++){
   int span=SPLIT(s,m,k,work,mate,288);if(span&&(k%12+span>12||(span!=1&&span!=2&&span!=4)))return 0;
  }
  const Extension*z=&s->extra[m];
  if(z->town[3]>5||z->x>95||z->y>95||z->fx>88||z->fy>88||z->dx>2||z->dy>2||z->town[0]>139||z->town[2]>13)return 0;
  const Estate*e=&s->estate[m];
  for(int j=0;j<SILO_CAP;j++)if(STORAGE54(s,m,j,sim,lot)>16)return 0;
  if(e->fields>FIELD_CAP||(!a->fresh&&e->stores<nstore[m])||e->stores>STORE_CAP||(!a->fresh&&e->capacity<siloMax[m])||e->capacity>SILO_CAP)return 0;
  for(int j=0;j<e->fields;j++)if(PICK54(s,m,j,estate,field)[0]>88||PICK54(s,m,j,estate,field)[1]>88||PICK54(s,m,j,estate,field)[2]>16)return 0;
  for(int j=0;j<e->stores;j++){
   const u16*p=SPLIT(s,m,j,estate,store,24);if(p[0]<66||p[0]>69||p[1]>96-(p[0]==69?4:3)||p[2]>96-(p[0]==66?2:3)||p[3]>12||!p[3])return 0;
  }
  for(int j=0;j<e->capacity;j++)if(STORAGE54(s,m,j,estate,silos)[0]>=96||STORAGE54(s,m,j,estate,silos)[1]>=96)return 0;
 }
 for(int m=0;m<8;m++)for(int i=0;i<s->estate[m].fields;i++){
  int p=PICK54(s,m,i,f,plan);
  if(p && ((p&~4096)>=3840))return 0;
  if(PICK54(s,m,i,sim,beds).last>8||PICK54(s,m,i,sim,beds).tile>=944||PICK54(s,m,i,sim,beds).rotation>=16||PICK54(s,m,i,sim,beds).crop>=16||PICK54(s,m,i,sim,beds).care>4)return 0;

 }
 return 1;
}
typedef u32 Word91 __attribute__((may_alias));
_Static_assert(__alignof__(Save)>=4 && sizeof(Save)%4==0,"word hash alignment");
// FNV-1a on aligned, little-endian Save bytes. A zero word contributes
// exactly four multiplies. Pre-fold the multiplier, keeping the DOS port's
// original bytewise digest for every nonzero word.
static SAVEFAST91 u32 digest(const Save*s){
 const Word91*p=(const Word91*)s;
 const u32 k=16777619u;u32 h=2166136261u;
 for(u32 i=0;i<sizeof(Save)/4-1;i++){
  u32 v=p[i];
  if(!v){h*=k*k*k*k;continue;}
  h=(h^(v&255))*k;h=(h^((v>>8)&255))*k;
  h=(h^((v>>16)&255))*k;h=(h^(v>>24))*k;
 }
 return h;
}
static void seal(void){state.seq++;state.hash=digest(&state);}
#include "platform.h"
static int clip(int v,int max){return v<0?0:v>max?max:v;}
static int wrap(int v,int lim){return v<0?lim-1:v>=lim?0:v;}
static void center(int x,int y){X=clip(x-14,66);Y=clip(y-9,76);}
static int product(void){return part==0?row+25:part==1?row:row+21;}
static const char*item(int i){return i>=25?cropName[G(i-25)]:label[i];}
static int stallTaken(int,int);
// DOS uses three rows per column, even in a 3x2 shed. Its two empty
// padding cells were R84 slots 2 and 5. Keep the other four saved slot
// numbers and map the two unused coordinates to the third column.
static int physical88(int b,int j){
 if(D(b)[0]==66)return j==2?6:j==5?7:j;
 return j;
}
static int storage88(int b,int x,int y){
 int dx=x-D(b)[1],dy=y-D(b)[2],small=D(b)[0]==66;
 if((unsigned)dx>=(D(b)[0]==69?4u:3u)||(unsigned)dy>=(small?2u:3u))return -1;
 return small&&dx==2?2+3*dy:3*dx+dy;
}
static int storageX88(int b,int j){return D(b)[1]+physical88(b,j)/3;}
static int storageY88(int b,int j){return D(b)[2]+physical88(b,j)%3;}
static int retired(int);
// A legacy save may have sold an initially stored machine without freeing
// the second cell. Do not resurrect it from the immutable scenario table.
static int initial88(int b,int j){
 if(b>=24||(RELEASED(b)[j>>3]&(1<<(j&7))))return 0;
 int id=INITIAL(b,j);
 if((id>=5&&id<=7)||(id&&D(b)[0]==66&&(j==2||j==5))){
  int x=storageX88(b,j),y=storageY88(b,j);
  for(int i=fleetOffset[N];i<fleetOffset[N+1];i++){
   const u8*r=fleetData[i];
   if(r[6]||(r[0]==7?6:r[0])!=id-1)continue;
   if((r[1]==x&&r[2]==y)||(id>=5&&r[1]+!!(r[3]&2)==x&&r[2]+!(r[3]&2)==y))
    return retired(i)?0:id;
  }
 }
 return id;
}
static int freecell(int b,int j){
 return !(EXTRA.phase&&EXTRA.phase<4&&EXTRA.dest==b*12+j)&&!LOST(b)&&(unsigned)j<D(b)[3]&&!stallTaken(b,j)&&!BIN(b)[j]&&!initial88(b,j);
}
static int space(int b,int j,int i){
 if(!freecell(b,j))return 0;
 int t=D(b)[0];
 if(i>=25)return 1;
 if(i>=21)return t>=67;
 if(t>=68)return 0;
 if(i<4)return 1;
 // Mate spans in saved games are 2 (+1) and 4 (+3). Never wrap a
 // vertical machine from the end of one column into the next column.
 for(int offset=1;offset<=3;offset+=2){
  int k=j+offset;
  if(!freecell(b,k))continue;
  int dx=storageX88(b,k)-storageX88(b,j),dy=storageY88(b,k)-storageY88(b,j);
  if(dx*dx+dy*dy==1)return offset+1;
 }
 return 0;
}
// DOS iterates equipment records 1..126 (0xF8D2). Stored implements,
// outdoor vehicles and crop dusters all use the same records.
enum { EQUIPMENT_CAP102=126 };
static int aircraftCount102(void);
static int equipmentCount102(void){
 int n=aircraftCount102();
 for(int i=fleetOffset[N];i<fleetOffset[N+1];i++)n+=!retired(i);
 for(int k=0;k<E.stores*12;k++)n+=!!MATE(k);
 for(int k=0;k<yardCount102;k++)n+=!!yard102[k].item;
 return n;
}
static int equipmentFull102(void){return equipmentCount102()>=EQUIPMENT_CAP102;}
static void recordPurchase102(int i){
 EXTRA.ledger[0][i>=25?5:i>=21?6:7]+=P(i);L.expense+=P(i);F.cash-=P(i);if(L.consumed[i])L.consumed[i]--;else F.bought[i]++;
}
static void buy(int which,int slot){
 int i=product(),size=space(which,slot,i);
 if(!size||(i<7&&equipmentFull102())){alert=5;return;}
 if(F.cash<P(i)){alert=6;return;}
 recordPurchase102(i);
 if(i<7){int k=12*which+slot;MATE(k)=size;WEAR(k)=USAGE(k)=0;}
 BIN(which)[slot]=i+1;
 if(size>1)BIN(which)[slot+size-1]=i+1;
 alert=7;sound=FX_PLOPITEM;
}
static int text(int x,int y,const char*s){
 while(*s&&x<30){int k=*s++;view[32*y+x++]=k>=32&&k<96?848+k:880;}return x;
}
static int number(int x,int y,u32 v){
 u32 q=1000000000;
 while(q>v&&q>1)q/=10;
 while(q&&x<30){int d=0;while(v>=q){v-=q;d++;}view[32*y+x++]=896+d;q/=10;}
 return x;
}
static void money(int x,int y,int v){number(text(x,y,"$"),y,v);}
// End is exclusive. Dollar sign and digits move as a single unit.
static int start79(int end,u32 amount){while(amount>=10){amount/=10;end--;}return end-1;}
static void rightNumber79(int end,int y,u32 amount){number(start79(end,amount),y,amount);}
static void dollars79(int end,int y,u32 amount){int x=start79(end,amount);text(x-1,y,"$");number(x,y,amount);}
static void clear(int y,int h){for(int a=y*32;a<(y+h)*32;a++)view[a]=880;}
static void head(const char*s){
 int x=27;for(u32 n=F.cash;n>=10;n/=10)x--;text(1,0,s);money(x,0,F.cash);
}
static int temperature(int);
static int windowRoot;
static int sellHerd;
static int running,elapsed,cursor;
static void homeField(void);
static int workTile(int,int);
static int naturalTile(int,int);
static void paintEstate(void);
// Presentation queue. An event only blocks play when its window is visible.
static u32 pending72[8];
static void queue72(int id){
 if(!(EXTRA.options&4)||id==52)pending72[N]|=1u<<(id==20?0:id-47);
}
#include "season.h"
#include "console.h"
#include "herd.h"
#include "tileui.h"
#include "sound.h"

// Flight owns the otherwise idle menu cache. Keep terrain separate from
// cropped fields, service overlays, and the three fixed HUD lines.
static int airScroll,scrollX,scrollY;
static int groundReady97,groundStep97;
static int editMove112(void){
 return mode==MAP&&!jet.screen&&!contestBox&&!JOBS.vote&&!JOBS.loanLost&&
  (tool||target||engineering==5||engineering==7||blueprint||
   (delivery>=5&&delivery!=BUY_STORE101));
}
static int plainMap97(void){
 return mode==MAP&&!jet.screen&&!contestBox&&!tool&&!engineering&&
        !blueprint&&!delivery&&!target&&!JOBS.vote&&!JOBS.loanLost;
}
static void rawView(void){

 if(mode==PAUSE&&editClosed102){clear(0,20);pauseView();return;}
 int cacheMode=mode==PAUSE;
 if((cacheMode&&menuCached)||(mode==MAP&&examCached96)){for(int k=0;k<640;k++)view[k]=menuGround[k];}
 else{
 if(airScroll||groundStep97){
  for(int j=0;j<20;j++)for(int i=0;i<30;i++){
   int x=i+scrollX,y=j+scrollY;
   view[j*32+i]=(unsigned)x<30&&(unsigned)y<20?menuGround[y*32+x]:workTile(X+i,Y+j);
  }
 }else for(int j=0;j<20;j++)for(int i=0;i<30;i++)view[j*32+i]=workTile(X+i,Y+j);
 // Only cache the ground. Redraw changing structures, crops and HUD after
 // reusing overlapping cells. Other render paths invalidate this snapshot.
 groundReady97=plainMap97()||(editMove112()&&!drag);
 if(jet.screen==2||groundReady97)for(int i=0;i<640;i++)menuGround[i]=view[i];
 if(mode==MAP||mode==LOAD||mode==FIELD||mode==PAUSE||mode==CHOICE||mode==EDITBAR){paintEstate();paintBeds();paintHouse();venueCells();drawAircraft();interior54();drawStations(X,Y,0,20);}
 if(cacheMode){for(int k=0;k<640;k++)menuGround[k]=view[k];menuCached=1;}
 }
 if(jet.screen){airView();return;}
 if(mode==LOAD)return;
 if(mode==PAUSE){pauseView();return;}

 if(mode==MAP||mode==EDITBAR||mode==CHOICE){mapView();return;}
 clear(0,20);
 if(mode==MARKET)seasonView();
 if(alert)text(1,18,msg[alert]);
}
#include "windows.h"
void init(void){
 manualMarks102=0;editClosed102=0;
 yardCount102=planeCount102=0;
 buyTab=BUY_ANIMALS;buyChoice=1;saveQuit100=0;
 active84=pick84=confirm84=writing84=error84=editing90=0;
 title90=toolHelp99=fileCrop90=confirmCrop90=bootLoad93=atlasFocus98=0;
 for(int i=0;i<3;i++)for(int j=0;j<9;j++)label90[i][j]=0;
 actions72=fieldTool72=event72=repeatBuy72=0;for(int i=0;i<8;i++)pending72[i]=0;invalidateNav();marketPage=contestBox=0;
 routesDirty=1;terrainKey=hydroKey=0;
 lossDismiss=pressed75=foreign90=auto75=voteTicks75=0;townRandom75=0x33;
 for(int j=0;j<8;j++)due75[j]=0;
 houseNotice=houseClock=held54=0;jet=(Flight){0};
 menuCached=examCached96=0;
 saleFocus97=assetList=0;resetFinance();sellHerd=engineering=delivery=0;desktop();project=seedSlot=blueprint=armed=0;song=9;
 tool=drag=pauseOrigin=running=elapsed=cursor=target=pauseRow=0;
 baseline93();
 mode=part=row=card=alert=sound=0;ui=1;homeField();
 render();
}
// 50 Hz event clock converted to GBA VBlanks (16777216/280896 Hz).
enum { VOTE75=4205, YEAR75=1225 };
static void closeYear75(void){
 auto75=0;mode=MAP;render();
}
static void aboutTime102(int frames){
 // DOS ABOUT: the title lasts 512 ticks and each credit lasts 384 at 50 Hz.
 if((mode!=ABOUT77&&mode!=LOGO77)||EXTRA.notice||event72)return;
 creditElapsed102+=frames*4389*50;
 int delay=(mode==ABOUT77?512:384)*262144;
 if(creditElapsed102<delay)return;
 creditElapsed102-=delay;
 if(mode==ABOUT77){creditPage78=0;mode=LOGO77;}
 else if(++creditPage78>=PAGE78){creditPage78=0;mode=ABOUT77;}
 render();
}
static void timers75(void){
 if(mode==MAP&&sheet==BG74_VOTE&&JOBS.vote){
  if(++voteTicks75>=VOTE75){timeout75();voteTicks75=pressed75=0;render();}
 }else voteTicks75=0;
 if(auto75){if(!--auto75)closeYear75();return;}
 if(!due75[N])return;
 if(mode==REPORT){due75[N]=0;return;}
 if(mode!=MAP||sheet||event72||pending72[N]||houseNotice||contestBox||jet.screen||JOBS.vote||
    JOBS.loanLost||EXTRA.notice||engineering||blueprint||tool||delivery)return;
 due75[N]=0;mode=REPORT;auto75=YEAR75;render();
}
// EXAMINE is visible only while A is held. Consume the release frame too,
// so a simultaneous key press cannot act on the map underneath.
static int examineKeys96(int held,int pressed){
 if(mapHelp72){
  if(!(held&4)||mode!=ATLAS){mapHelp72=0;dirty72=1;if(mode==ATLAS)render();}
  return 0;
 }
 if(bankHelp101){
  if(!(held&1)||mode!=BANK){bankHelp101=0;if(mode==BANK)render();}
  return 0;
 }
 if(toolHelp99){
  if(!(held&1)||mode!=EDITBAR)toolHelp99=0;
  return 0;
 }
 if(mode!=EXAM72)return pressed;
 if(!(held&1)){mode=MAP;render();examCached96=0;}
 return 0;
}
static void atlasKey98(int k,int d,int h){
 if(mapHelp72)return;
 if(k&2){
  if(atlasFocus98){atlasFocus98=0;mx72=tx;my72=ty;dirty72=1;}
  else{mode=PAUSE;windowRoot=0;}
  return;
 }
 if(k&4){mapHelp72=dirty72=1;return;}
 if(!atlasFocus98){
  int next=layer72;
  if(k&1)atlasFocus98=1;
  else if(k&768)next=wrap(layer72+(k&256?1:-1),9);
  // Overhead (0) has no DOS icon. Icons 1..8 occupy four pairs.
  else if(!layer72)next=d<0?7:h<0?8:(d||h)?1:0;
  else if(d){next=layer72+2*d;if(next<1||next>8)next=0;}
  else if(h)next=1+((layer72-1)&~1)+(h>0);
  if(next!=layer72)sound=FX_CLICK;
  if(next!=layer72||atlasFocus98){layer72=next;dirty72=1;}
  return;
 }
 if(k&1){
  if(layer72==1){tradeParcel101(parcelIndex(mx72,my72));return;}
  // Preserve the position of the EDIT pointer inside its window. A second
  // centering/scroll pass would move the view away from the preview.
  int x=atlasOriginX104(),y=atlasOriginY104();
  tx+=x-X;ty+=y-Y;X=x;Y=y;
  sound=0;mode=MAP;atlasFocus98=0;
 }else if(k&240){
  int dx=!!(k&16)-!!(k&32),x,y;
  if(layer72==1){
   x=clip(mx72+dx*8,95);y=clip(my72+d*8,95);
  }else{
   // One world cell per D-pad step, matching the DOS drag resolution.
   x=clip(atlasOriginX104()+dx,66)+(tx-X);
   y=clip(atlasOriginY104()+d,76)+(ty-Y);
  }
  if(x!=mx72||y!=my72){mx72=x;my72=y;dirty72=1;}
 }
}
void action(int k){
 if(title90)return;
 if(auto75){if(k&3)closeYear75();return;}
 if(k&1)invalidateNav();
 int d=(k&128?1:0)-(k&64?1:0),h=(k&272?1:0)-(k&544?1:0),a=k&1,b=k&2;
 int canRestore96=!(k&240)&&!sheet&&(ui||!alert);
 int move97=(k&240)&&!(k&~240)&&!sheet&&!alert&&plainMap97();
 alert=0;sound=(k&3)?FX_CLICK:0;
 if(mode==PAUSE||mode==BANK||(mode==MAP&&!sheet&&!jet.screen&&!contestBox&&!tool&&!delivery&&!engineering&&!blueprint))sound=0;
 if(liveClock93()&&EXTRA.notice&&!jet.screen&&!contestBox){if(k&3){EXTRA.notice=0;render();}return;}
 if(event72&&liveClock93()){if(k&3){event72=0;render();}return;}
 if(mode==REMODEL){if(k&11){mode=MAP;houseNotice=0;render();}return;}
 if(mode==ABOUT77||mode==LOGO77){
  if(k&2){mode=PAUSE;render();}
  return;
 }
 if(mode==EXPERT){expertKey(k,d,h);render();return;}
 if(contestBox){contestKey(k);render();return;}
 if(jet.screen==2){airKey(k,d,h);if(jet.screen==2){airView();return;}}
 else if(jet.screen)airKey(k,d,h);
 else if(mode==MAP){
  int x0=X,y0=Y;
  mapKey(k,d);
  if(editMove112()&&!drag&&(k&240)&&!(k&~240)&&groundReady97&&!sheet){
   scrollX=X-x0;scrollY=Y-y0;groundStep97=1;
  }
  if(move97&&mode==MAP){
   if(x0==X&&y0==Y){
    // A cursor is a sprite. Only the depot hint can change on this step.
    if(ui)playHUD();
    return;
   }
   if(groundReady97){scrollX=X-x0;scrollY=Y-y0;groundStep97=1;}
  }
  // EXAMINE freezes the farm. Reuse the idle pause buffer until release.
  // Rebuild instead if this key also moved the cursor or hid a message.
  if(mode==EXAM72){
   examCached96=canRestore96;
   if(examCached96)for(int i=0;i<640;i++)menuGround[i]=view[i];
  }
 }
 else if(mode==MARKET&&fileCrop90)cropKey90(k,h,d);
 else if(mode==EDITBAR)editKey(k,d,h);
 else if(mode==CHOICE)chooseFromMap(k,d,h);
 else if(mode==CATALOG)catalogKey(k,h,d);
 else if(mode==SILOS)saleKey97(k,d);
 else if(mode==BANK)banking(k,d,h);
 else if(mode==ATLAS)atlasKey98(k,d,h);
 else if(mode==LEDGER){if(a||b)mode=PAUSE;}
 else if(b&&windowRoot&&mode==windowRoot){mode=PAUSE;windowRoot=0;}

 else if(mode==PAUSE)pauseKey(k,d,h);
 else if(mode==FIELD)scheduleKey101(k,h,d);
 else if(mode==LOAD){
  if(editing90||((k&4)&&writing84&&!confirm84&&error84<4))nameKey90(k,d,h);
  else slotKey84(d,a,b);
  if(bootLoad93&&mode!=LOAD){
   // Leave the title load context intact until the region screen resumes.
   if(mode==PAUSE)title90=2;
   else bootLoad93=0;
  }
 }
 else if(mode>=SILOS)control(k);
 else if(mode==MARKET)seasonKey(k,d);
 else if(b)mode=pauseOrigin?PAUSE:MAP;
 if(mode!=SILOS)saleFocus97=assetList=sellHerd=0;
 if(mode==MAP){editClosed102=0;windowRoot=0;pauseOrigin=0;}
 if(mode==MAP&&(tx<X||tx>=X+30||ty<Y||ty>=Y+20))homeField();
 render();
}
#include "designer.h"
#include "run.h"
