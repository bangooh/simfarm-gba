static int sellMachine(int,int);
static void scar(int p){
 invalidateNav();
 if(bridgeAt(p)&&(unsigned)(baseAt(p)-39)<31)JOBS.cleared[p>>3]&=~(1<<(p&7));else mark(JOBS.cleared,p);WET[p>>3]&=~(1<<(p&7));
 state.works[N][p>>2]&=~(3<<((p&3)*2));CUT[p>>3]&=~(1<<(p&7));L.pad=0;
 for(int i=0;i<H.links;i++)if(H.switches[i][0]*96+H.switches[i][1]==p){
  --H.links;for(int a=0;a<3;a++)H.switches[i][a]=H.switches[H.links][a];break;
 }
}
static void loseDepot(int b){
 if(LOST(b))return;
 int x=D(b)[1],y=D(b)[2],k=D(b)[0]-63;
 if(EXTRA.phase){
  // The courier's tractor can be based in a third building. Release
  // its reservation before removing the contents, including that tractor.
  int ref=EXTRA.courier.ref;
  int home=ref>=213&&ref<LEASE_ID&&(ref-213)/12==b;
  if(ref>0&&ref<=212){
   const u8*r=fleetData[ref-1];
   home=!r[6]&&inside(r[1],r[2],x,y,widths[k],heights[k]);
  }
  if(home||EXTRA.source/12==b||EXTRA.dest/12==b){returnRig(&EXTRA.courier,0);EXTRA.phase=0;}
 }
 for(int j=0;j<D(b)[3];j++){
  int pos=b*12+j;
  if(MATE(pos))sellMachine(213+pos,1);
  else if(BIN(b)[j]>7){int id=BIN(b)[j]-1;L.consumed[id]++;BIN(b)[j]=0;}
  int id=INITIAL(b,j);
  if(id>7&&Q(id-1)>0&&!(RELEASED(b)[j>>3]&(1<<(j&7))))L.consumed[id-1]++;
 }
 for(int i=fleetOffset[N];i<fleetOffset[N+1];i++){
  const u8*r=fleetData[i];if(!r[6]&&inside(r[1],r[2],x,y,widths[k],heights[k]))sellMachine(i+1,1);
 }
 for(int i=0;i<widths[k];i++)for(int j=0;j<heights[k];j++)scar((x+i)*96+y+j);
 for(int i=0;i<H.size;i++)if(inside(AN(i).x,AN(i).y,x,y,widths[k],heights[k]))AN(i).flags&=~4;
 LOST(b)=1;sound=FX_EXPLODE;
 if(customDepot(b)&&F.bought[7+k])F.bought[7+k]--;
 else if(Q(7+k)>0)L.consumed[7+k]++;
}
static void loseSilo(int i){
 if(BROKEN54(i))return;
 int x=SILO54(i)[0],y=SILO54(i)[1],s=lotSize(i),built=customSilo(i);
 for(int k=0;k<E.capacity;k++)if(SILO54(k)[0]==x&&SILO54(k)[1]==y){
  BROKEN54(k)=1;LOT54(k)=0;QUALITY54(k)=0;
 }
 for(int a=0;a<s;a++)for(int b=0;b<s;b++)scar((x+a)*96+y+b);
 if(built&&F.bought[s+7])F.bought[s+7]--;
 else if(Q(s+7)>0)L.consumed[s+7]++;
}
static int wreckBuilding(int x,int y){
 for(int i=0;i<E.stores;i++){
  int k=D(i)[0]-63;
  if(!LOST(i)&&inside(x,y,D(i)[1],D(i)[2],widths[k],heights[k])){loseDepot(i);return 1;}
 }
 for(int i=0;i<E.capacity;i++){
  int w=lotSize(i);
  if(!BROKEN54(i)&&inside(x,y,SILO54(i)[0],SILO54(i)[1],w,w)){loseSilo(i);return 1;}
 }
 return 0;
}
static void strike(int x,int y,int damage){
 if((unsigned)x>=96||(unsigned)y>=96||wreckBuilding(x,y))return;
 int field=cropAt(x,y);
 if(field>=0){
  // DOS 0x266B0..0x266D9 accepts 680..839. Tile 840 is not a crop.
  int tile=PLOT54(field).tile;
  if(!tile)tile=baseAt(x*96+y);
  if(tile>=680&&tile<840)stripCrop(x,y,damage);
  return;
 }
 int p=x*96+y,v=baseAt(p),i=stationAt(x,y);
 if(i>=0){H.feeders[i]=(Supply){0};scar(p);return;}
 if((unsigned)(v-535)<4){if(!debit(25))return;BOOK81.misc+=25;}
 if(kind(p)||switchTile(p)||(v>=131&&v<=146)||(v>=172&&v<=176)||(v>=535&&v<=538))scar(p);
}
static int floodedNow(int x,int y){
 return (unsigned)x<96&&(unsigned)y<96&&floodAt(x*96+y)==EXT.town[0];
}
static void surge(void){
 for(int i=0;i<E.stores;i++)if(!LOST(i)){
  int k=D(i)[0]-63;
  for(int a=0;a<widths[k];a++)for(int b=0;b<heights[k];b++)
   if(floodedNow(D(i)[1]+a,D(i)[2]+b))loseDepot(i);
 }
 for(int i=0;i<E.capacity;i++)if(!BROKEN54(i)){
  int w=lotSize(i);
  for(int a=0;a<w;a++)for(int b=0;b<w;b++)if(floodedNow(SILO54(i)[0]+a,SILO54(i)[1]+b))loseSilo(i);
 }
 OUTDOOR102(i)if(!carGone102(i)&&floodedNow(CAR(i).x,CAR(i).y))sellMachine(carRef102(i),1);
}
