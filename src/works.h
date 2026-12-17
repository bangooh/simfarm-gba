// Each scenario has a 2-bit-per-cell overlay. Never mutate the DOS base map.
static int ax,ay,drag,tool;
static const char *const workName[]={"","DIRT ROAD","PAVED ROAD","FENCE","DITCH","TREES"};
static const int baseTile[]={0,161,150,177,87};
static int workAt(int p){return plantedTree(p)?5:bit(CUT,p)&&!surface(p)?4:surface(p);}
static int vehicleHere(int,int,int);
static int animalAt(int,int),stationAt(int,int);
static int claimed(int),owner(int);
static u8 blockers[1152];
static int cachedGround;
static int weatherTile(int);
static int townTile(int,int);
static int freeWorkCell105(int p){
 return cachedGround?!bit(blockers,p):
  vehicleHere(p/96,p%96,-1)<0&&animalAt(p/96,p%96)<0&&stationAt(p/96,p%96)<0;
}
static int ground(int p){
 int parcel=p/768*12+p%96/8;
 // Open terrain in the scenario and demolition scars survive a sale.
 // Neither confers building rights after the parcel changes hands.
 if(owner(parcel)!=1)return 0;
 if(EXTRA.fresh&&!reclaimed(p)&&(unsigned)(baseAt(p)-15)>=17)return 0;
 return !weatherTile(p)&&!wetCell(p)&&freeWorkCell105(p)&&
  (EXTRA.fresh||bit(openLand[N],p)||reclaimed(p)||(claimed(parcel)&&(unsigned)(baseAt(p)-21)<11))&&!occupied(p/96,p%96);
}
static int kind(int p){
 if(bridgeAt(p))return surface(p);if(ditch(p))return 4;int k=workAt(p);if(k)return k;
 if(bit(JOBS.cleared,p))return 0;int v=baseAt(p);
 for(int i=1;i<=3;i++)if((unsigned)(v-baseTile[i])<11)return i;
 return 0;
}
static int between(int v,int a,int b){return a<=b?(a<=v&&v<=b):(b<=v&&v<=a);}
static int edge(int x,int y){
 return ((x==ax||x==tx)&&between(y,ay,ty))||((y==ay||y==ty)&&between(x,ax,tx));
}
// The farm clock runs while placing a tool. Only a rendering pass should
// see the unfinished route, never vehicle movement or path caching.
static int preview(void){return cachedGround&&mode==MAP&&tool&&drag;}
// Render-only tile numbers. Keep the DOS tile in maps[] for simulation.
static int naturalTile(int p,int v){
 int row;
 if((unsigned)(v-131)<16)row=v-131;
 else if((unsigned)(v-535)<4)row=v-535+16;
 else return v;
 int i=20*(bareSoil[N][p]&3)+row;
 return i<48?635+i:848+i-48;
}
static int crossing(int p){
 int k=kind(p);
 return !bridgeAt(p)&&!switchTile(p)&&((tool<=2&&(k==4||(unsigned)(baseAt(p)-39)<31))||(tool==4&&(k==1||k==2)));
}
static int rock101(int p){
 return !reclaimed(p)&&(unsigned)(baseAt(p)-535)<4;
}
static int naturalObstacle(int p){
 int v=baseAt(p);
 return plantedTree(p)||(!bit(JOBS.cleared,p)&&((unsigned)(v-131)<16||(unsigned)(v-535)<4));
}
static int canGrade(int p){
 return (EXTRA.options&1)&&naturalObstacle(p)&&owner(p/768*12+p%96/8)==1&&!occupied(p/96,p%96);
}
static int canLay(int p){
 if(tool==5&&owner(p/768*12+p%96/8)!=1)return 0;
 if(crossing(p)||canGrade(p))return freeWorkCell105(p)&&!weatherTile(p);
 return ground(p)&&!workAt(p);
}
// AUTO DOZE changes both the cell and the connectors on its neighbors.
// Survey, preview and commit must recognize the same removable obstacles.
static int plannedWork105(int x,int y){
 return preview()&&edge(x,y)&&canLay(x*96+y);
}
static int neighbor(int x,int y){
 if((unsigned)x>=96||(unsigned)y>=96)return 0;
 return plannedWork105(x,y)?tool:kind(x*96+y);
}
static int workTile(int x,int y){
 int p=x*96+y,v=baseAt(p);
 if(EXTRA.fresh)v=soilTile102(v,soilBand102());
 if(EXT.danger[2])v=waterTile97(p,v);
 int ghost=plannedWork105(x,y);
 if((bit(CUT,p)||ghost)&&!weatherTile(p)){
  if(ghost?tool==5:plantedTree(p))return naturalTile(p,131+((p*13+(p>>4)+N)&15));
  if(bridgeAt(p)||(ghost&&crossing(p))){
   return 172;
  }
 }
 if(!ghost&&!JOBS.zone[(x>>3)*12+(y>>3)]&&!E.pad&&!H.links&&!EXT.danger[2]&&!EXT.danger[3]&&!bit(JOBS.cleared,p)&&!workAt(p)){
  if(v==120||v==121)return 120+(L.day&1);
  if((unsigned)(v-87)>=22&&(unsigned)(v-150)>=22&&(unsigned)(v-177)>=11)return naturalTile(p,v);
  if(!(x&&workAt(p-96))&&!(x<95&&workAt(p+96))&&!(y&&workAt(p-1))&&!(y<95&&workAt(p+1))&&
     (!preview()||(!edge(x-1,y)&&!edge(x+1,y)&&!edge(x,y-1)&&!edge(x,y+1)))){
   if((unsigned)(v-87)<22)return 87+(v-87)%11+11*flooded(p);
   return v;
  }
 }
 int effect=weatherTile(p);if(effect)return effect;
 int city=townTile(x,y);if(city>=0)return city;
 if(reclaimed(p))v=soilBand102()+(bareSoil[N][p]&3);
 else v=naturalTile(p,v);
 int val=switchTile(p);if(val)return val;
 if(v==120||v==121)return 120+(L.day&1);
 if(!ghost&&!bit(CUT,p)&&(unsigned)(v-87)<22){
  int id=87+(v>=98?v-98:v-87)+11*flooded(p);
  if(!preview()&&!(x&&bit(CUT,p-96))&&!(x<95&&bit(CUT,p+96))&&!(y&&bit(CUT,p-1))&&!(y<95&&bit(CUT,p+1)))return id;
  v=id;
 }
 int k=ghost?tool:kind(p);
 if(!k)return v;
 // Preserve the original drawing unless a nearby connection changes.
 int mask=0,update=ghost||workAt(p);
 static const signed char dx[]={0,1,0,-1},dy[]={-1,0,1,0};
 for(int i=0;i<4;i++){
  int u=x+dx[i],w=y+dy[i];
  if(neighbor(u,w)!=k&&!(k==4&&(unsigned)u<96&&(unsigned)w<96&&conducts(u*96+w)))continue;
  mask|=1<<i;
  if(workAt(u*96+w)||(preview()&&edge(u,w)))update=1;
 }
 static const u8 offset[]={0,0,1,2,0,0,3,4,1,5,1,6,7,8,9,10};
 if(k==4)return 87+(update?offset[mask]:(v-87)%11)+(ditch(p)&&flooded(p)?11:0);
 return update?baseTile[k]+offset[mask]:v;
}
// Inclusive endpoints, each corner counted once. Validate the whole path before charging.
static void invalidateNav(void);
static void scar(int);
static int cost54;
static int unitCost(void){return tool==5?10:worksPrice[N][tool];}
static int cellPrice105(int cross,int grade){return cross?40:unitCost()+25*grade;}
static int survey(int commit){
 cost54=0;
 if(commit)invalidateNav();
 int n=0;
 int l=ax<tx?ax:tx,r=ax>tx?ax:tx,t=ay<ty?ay:ty,b=ay>ty?ay:ty;
 for(int x=l;x<=r;x++)for(int y=t;y<=b;y++){
  if(x!=l&&x!=r&&y!=t&&y!=b){y=b-1;continue;}
  int p=x*96+y;
  if(tool==3&&switchTile(p)==192){
   if(animalAt(x,y)>=0||vehicleHere(x,y,-1)>=0)return -1;
   n++;cost54+=unitCost();
   if(commit)for(int k=0;k<H.links;k++)if(H.switches[k][0]==x&&H.switches[k][1]==y){
    H.links--;for(int a=0;a<3;a++)H.switches[k][a]=H.switches[H.links][a];break;
   }
   continue;
  }
  if(kind(p)==tool||(bridgeAt(p)&&tool==4))continue;
  if(!canLay(p))return -1;
  int cross=crossing(p),grade=canGrade(p);
  n++;cost54+=cellPrice105(cross,grade);
  if(commit){
   int s=tool==5?3:tool==4?(cross?kind(p):0):tool;
   if(grade)scar(p);
   if(tool>=4||cross)mark(CUT,p);
   state.works[N][p>>2]|=s<<((p&3)*2);
  }
 }
 return n;
}
static void buildKey(void){
 sound=FX_UHOH;
 if(!drag){
  int p=tx*96+ty;
  if(!canLay(p)&&kind(p)!=tool){alert=13;return;}
  ax=tx;ay=ty;drag=1;sound=0;return;
 }
 int n=survey(0);
 if(n<=0){alert=n?13:14;return;}
 if(!debit(cost54)){alert=6;return;}
 EXTRA.ledger[0][9]+=cost54;survey(1);if(tool==4||tool<=2)flow();drag=0;alert=15;sound=tool==5?FX_PLOPITEM:FX_PLOPTOOL;
}
static void workHUD(int line){
 int n=drag?survey(0):1;
 clear(line,2);text(0,line,workName[tool]);
 if(alert)text(11,line,msg[alert]);
 else if(n<0)text(11,line,"BLOCKED");
 else{int p=tx*96+ty;pair(11,line,"N",n);money(17,line,drag?cost54:cellPrice105(crossing(p),canGrade(p)&&kind(p)!=tool));}
 pair(24,line,"X",tx);pair(27,line,"Y",ty);
 if(drag){
  text(0,line+1,"B:CANCEL  A:BUILD");
  int w=1+(ax<tx?tx-ax:ax-tx),h=1+(ay<ty?ty-ay:ay-ty);
  int j=number(19,line+1,w);number(text(j,line+1,"X"),line+1,h);
 }else text(0,line+1,"D-PAD:MOVE   B:EXIT A:START");
}
