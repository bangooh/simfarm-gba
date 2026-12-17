typedef struct {
 u16 f[16],tile;
 short anchor;u8 rotation,crop,roll[3],care,last;
} Plot;
typedef struct {
 Plot beds[16];
 u16 years,profile;u16 market[16],seed[16],quality[28],rng,now;
 u8 lot[28],day,buy,lease,trend,small,consumed[41],released[24][2];
 u32 income,expense,sold,stored,failed,planted,picked;
 u16 skySeed,sky; signed char balance;u8 wet,wind,pad;
} Live;
typedef struct {
 u16 store[24][5];
 u8 field[16][5],silos[28][2],capacity,stores,fields,pad;
} Estate;
typedef struct {u16 age;u8 x,y,sp,h,walk,food,drink,health,flags,preg;} Animal;
typedef struct {u16 qty;u8 x,ytype;} Supply;
typedef struct {
 Animal stockroom[64];Supply feeders[96];u16 random,turn;u8 size,births,lost,pad;
 u32 debt,installment;u8 rate,late,land[18],landWet;
 u8 sites[32][3],level[32],siteN,links,order[32],switches[48][3];
} Pasture;
typedef struct {u8 x,y,h,toX,toY,hist[6],pad;} Vehicle;
// SSM has 127 records of 56 bytes at 10739. Slot zero is reserved. Each outdoor
// purchase needs a stable location and reference while it is on assignment.
// Keep the simulation layout stable for in-memory rollback.
enum { YARD_CAP102=126, YARD_ID102=600, SCEN_CARS102=67 };
typedef struct {Vehicle car;u8 item,wear,usage;} YardRig102;
static YardRig102 yard102[YARD_CAP102];
static int yardCount102;
// The first two aircraft remain in the original farm record.
enum { PLANE_CAP102=126, PLANE_ID102=YARD_ID102+YARD_CAP102 };
typedef struct {u8 lot,fuel,tank,damage,chemical,age;} SparePlane102;
static SparePlane102 planes102[PLANE_CAP102-2];
static int planeCount102;
static int isYard102(int ref){return (unsigned)(ref-YARD_ID102)<YARD_CAP102;}
typedef struct {u8 bare[16][8];u32 pot,carry;u8 danger[6],x,y,fx,fy,dx,dy,focus,phase,town[4],ticks[2];} Extension;
#define EXT state.extra[N]
typedef struct {u16 ref;u8 x,y,h,age;} Rig;
typedef struct {Rig lead,tool,truck;u8 kind,stage,step,bin,paid,hand;} Job;
typedef struct {
 Job jobs[16];u8 wear[288],mate[288],usage[288];
 u32 income0,expense0,tax,due,lastRevenue,lastExpense;
 u8 grace,vote,zone[144],lost[24],destroyed[28],loanLost,hangar,climate,fuel,assigned;
 u8 cleared[1152];u16 seed0;u8 tank,chemical,flags,disabled,damage,pad;
} Work;
#define JOBS state.work[N]
typedef struct {u8 x,y,dir,type;} StreetCar;
typedef struct {u16 history[16][30],stream; u8 active[16],tier,frame;StreetCar cars[16];} Local;
#define LOCAL state.local[N]
typedef struct {
 Plot beds[8];Job jobs[8];u8 field[8][5],bare[8][8];u16 plan[8],deal[8];
 u8 fresh,house,hub0,notice;short delta[3];u8 before[2],current[2],scale[3],initialized;u16 quality[36];u8 silos[36][2],lot[36],destroyed[36];Rig courier;u16 source,dest;u8 phase,barrel,planeAge,otherAge;Animal more[32];u8 markers[24][16];u16 later[24][15],wreck[16];
 u8 parked,fuel,tank,damage,chemical,second,options,temp;
 u32 ledger[2][12];
} Addon;
#define EXTRA state.addon[N]
#define HOMESITE (EXTRA.fresh?EXTRA.house:homeLot[N])
#define TOWNBASE (EXTRA.fresh?EXTRA.hub0:12*hub[N][0]+hub[N][1])
enum {FIELD_CAP=48, SILO_CAP=64, STORE_CAP=32, MACHINE_CAP=384, LEASE_ID=597};
typedef struct {
 Plot beds[24];Job jobs[24];u8 field[24][5],bare[24][8];u16 plan[24],deal[24];
 u8 markers[24][16];u16 later[24][15];
 Animal herd[159];u16 rainDays[2];
 u16 store[8][5];u8 lost[8],bin[8][12],released[8][2],mate[96],wear[96],usage[96];
} More;
#define MORE state.more[N]
#define V81 CROP_SAVE_MAGIC90
// Keep the R84 book width. The former partial flag has no meaning for
// any page accepted by the three-slot reader. Preserve old bytes on load.
typedef struct {u32 machines,gains,losses,animals,leases,misc,reserved;} Books81;
#define BOOK81 state.books[N]
typedef struct {u32 magic,seq,map;Farm f[8];Live sim[8];u8 works[8][2304];Estate estate[8];u8 cut[8][1152],filled[8][1152];Pasture pastures[8];Vehicle vehicles[67];u8 wear[212],usage[212],offroad[8];Extension extra[8];Work work[8];Local local[8];Addon addon[8];More more[8];Books81 books[8];u32 hash;} Save;
#define SPLIT(s,m,i,root,f,limit) (*((i)<(limit)?&(s)->root[m].f[i]:&(s)->more[m].f[(i)-(limit)]))
#define LATER(i) SPLIT((&state),N,i,addon,later,24)
#define MARKERS(i) SPLIT((&state),N,i,addon,markers,24)
#define BIN(i) SPLIT((&state),N,i,f,bin,24)
#define RELEASED(i) SPLIT((&state),N,i,sim,released,24)
#define LOST(i) SPLIT((&state),N,i,work,lost,24)
#define MATE(i) SPLIT((&state),N,i,work,mate,288)
#define WEAR(i) SPLIT((&state),N,i,work,wear,288)
#define USAGE(i) SPLIT((&state),N,i,work,usage,288)
#define INITIAL(i,j) ((i)<24?contents[N][i][physical88((i),(j))]:0)
#define STORAGE54(s,m,i,root,member) (*((i)<28?&(s)->root[m].member[i]:&(s)->addon[m].member[(i)-28]))
#define SILO54(i) STORAGE54((&state),N,i,estate,silos)
#define LOT54(i) STORAGE54((&state),N,i,sim,lot)
#define QUALITY54(i) STORAGE54((&state),N,i,sim,quality)
#define BROKEN54(i) STORAGE54((&state),N,i,work,destroyed)
#define PICK54(s,m,i,root,member) (*((i)<16?&(s)->root[m].member[i]:(i)<24?&(s)->addon[m].member[(i)-16]:&(s)->more[m].member[(i)-24]))
#define FIELD54(i) PICK54((&state),N,i,estate,field)
#define PLOT54(i) PICK54((&state),N,i,sim,beds)
#define PLAN54(i) PICK54((&state),N,i,f,plan)
#define DEAL54(i) PICK54((&state),N,i,f,deal)
#define JOB54(i) PICK54((&state),N,i,work,jobs)
#define BARE54(i) PICK54((&state),N,i,extra,bare)
#define L state.sim[N]
#define BEDS L.beds
#define BED PLOT54(I)
#define NOW L.now
#define CROP BED.crop
#define DATA BED.f
#define E state.estate[N]
static int resetOnly=0;
static void estates(Save*s){
 for(int n=0;n<8;n++){
  if(resetOnly&&resetOnly-1!=n)continue;Estate*e=&s->estate[n];e->fields=count[n];e->stores=nstore[n];e->capacity=siloMax[n];e->pad=0;
  for(int j=0;j<16;j++)for(int k=0;k<5;k++)e->field[j][k]=farm[n][j][k];
  for(int j=0;j<e->fields;j++)e->field[j][2]=j+1;
  for(int j=0;j<24;j++)for(int k=0;k<5;k++)e->store[j][k]=depot[n][j][k];
  for(int j=0;j<28;j++)for(int k=0;k<2;k++)e->silos[j][k]=siloXY[n][j][k];
 }
}
static void newSky(Live*,int);
static void startLive(Save *s){
 for(int n=0;n<8;n++){
  if(resetOnly&&resetOnly-1!=n)continue;Live *l=&s->sim[n];
  for(u32 j=0;j<sizeof(Live);j++)((u8*)l)[j]=0;
  l->day=defaults[n][0];l->now=today[n];l->buy=defaults[n][1];l->lease=defaults[n][2];
  l->rng=defaults[n][3];l->small=0x33;
  l->wet=facts[n][0][6]/2;l->wind=winds[n][l->now];l->skySeed=l->rng;
  newSky(l,n);
  for(int i=0;i<16;i++){
   l->market[i]=price[n][i];l->seed[i]=stock[n][i+25][1];
   Plot *p=&l->beds[i];p->crop=p->rotation=farm[n][i][4];p->anchor=facts[n][i][0];
   for(int j=0;j<16;j++)p->f[j]=facts[n][i][j];
   for(int j=0;j<3;j++)p->roll[j]=rates[n][i][j];
  }
 }
}

#define H state.pastures[N]
static inline Animal*at54(Save*s,int i){return i<64?&s->pastures[s->map].stockroom[i]:i<96?&s->addon[s->map].more[i-64]:&s->more[s->map].herd[i-96];}
#define animal54(i) at54(&state,(i))
#define AN(j) (*animal54(j))
static void initPasture(Save*s){
 for(int m=0;m<8;m++){
  if(resetOnly&&resetOnly-1!=m)continue;Pasture*v=&s->pastures[m];
  for(unsigned i=0;i<sizeof(*v);i++)((u8*)v)[i]=0;
  v->landWet=8;v->rate=15;v->siteN=waterCount[m];
  for(int j=0;j<v->siteN;j++){
   const u8*w=waterSites[m][j];
   for(int k=0;k<3;k++)v->sites[j][k]=w[k];
   if(w[0]==16)for(int k=0;k<12;k++)if(towerStart[m][k][0]==w[1]&&towerStart[m][k][1]==w[2]){
    v->level[j]=towerStart[m][k][2];v->order[k]=j+1;break;
   }
  }
  v->size=herdN[m];v->random=defaults[m][3];v->turn=defaults[m][3];
  for(int j=0;j<v->size;j++){
   const u16*a=openingFlock[m][j];
   v->stockroom[j]=(Animal){a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10]};
  }
  for(int j=0;j<96;j++){
   const u16*r=openingFeed[m][j];v->feeders[j]=(Supply){r[0],r[1],r[2]};
  }
 }
}
static int validPasture(const Pasture*v,const Addon*extra,const More*ext){
 if(v->landWet>12||v->rate<8||v->rate>15||v->debt>9999999||v->installment>9999999)return 0;
 if(v->siteN>32||v->links>48)return 0;
 for(int i=0;i<32;i++)if(v->order[i]>v->siteN)return 0;
 for(int i=0;i<v->siteN;i++)if(v->sites[i][0]<14||v->sites[i][0]>16||v->sites[i][1]>=96||v->sites[i][2]>=96)return 0;
 for(int i=0;i<v->links;i++)if(v->switches[i][0]>=96||v->switches[i][1]>=96)return 0;
 if(v->pad>16)return 0;
 for(int i=0;i<v->size;i++){
  const Animal*a=i<64?&v->stockroom[i]:i<96?&extra->more[i-64]:&ext->herd[i-96];
  if(a->x>=96||a->y>=96||a->sp>=4||a->h>=8)return 0;
 }
 for(int i=0;i<96;i++)if(v->feeders[i].x>=96||(v->feeders[i].ytype&127)>=96)return 0;
 return 1;
}
static void fleetInit(Save*s){
 for(int i=0;i<212;i++){s->wear[i]=fleetData[i][4];s->usage[i]=fleetData[i][5];}
 for(int m=0;m<8;m++)s->offroad[m]=0;
 for(int i=0;i<67;i++){
  const u8*r=fleetData[outIndex[i]];
  s->vehicles[i]=(Vehicle){r[1],r[2],r[3],r[1],r[2],{0},0};
 }
}
static __attribute__((noinline)) int validFleet(const Save*s){
 for(int i=0;i<67;i++){
  const Vehicle*v=s->vehicles+i;
  if(v->x>=96||v->y>=96||v->toX>=96||v->toY>=96||v->h>6||(v->h&1))return 0;
 }
 return 1;
}
