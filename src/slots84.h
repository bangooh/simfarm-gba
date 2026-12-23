// Three logical saves in four 32 KiB pages. A page never crosses a bank.
// The header sector is committed last. The previous page stays live until verified.
enum { PAGE84=32768, HDR84=28, SLOT102=0x32303153 };
static int active84,pick84,writing84,confirm84,error84;
typedef struct {int page;u32 seq,farm,cash;} Entry84;
static Entry84 entries84[3];
static volatile u8 *page84(int i){
 return redRead(i>>1)+(i&1)*PAGE84;
}
static void restore84(void){
#ifndef HOSTCHECK
 redBank(0);
#endif
}
static int header84(const volatile u8*p){
 u32 n=read32(p+4);
 return read32(p)==SLOT102&&n>HDR84+8&&n<=PAGE84&&read32(p+16)<3&&read32(p+20)<8&&
  read32(p+8)==streamHash(p+12,n-12);
}
// The simulation still addresses scenario-indexed arrays. Materialize only
// their fixed defaults on boot/load, never copy inactive user farms to Flash.
static void evaluation54(int);
static void baseline93(void){
 for(u32 i=0;i<sizeof(state)/4;i++)((Word91*)&state)[i]=0;
 state.magic=V81;resetOnly=0;
 startLive(&state);estates(&state);initPasture(&state);fleetInit(&state);
 for(N=0;N<8;N++){F.cash=startCash[N];initLocal(&state,N);evaluation54(0);X=home[N*2];Y=home[N*2+1];}
 N=0;
}
// S102 keeps the page envelope, sequence and optional name. The body starts
// with the CRP fingerprint and a second FNV over metadata + decoded bytes.
// A bit mask per eight bytes flags the literal (nonzero) bytes. Even a fully
// populated farm fits without retries, a heap, or a second Save in RAM.
enum { BODY93=HDR84+8,
 RAW_MAX93=sizeof(Save)/8+sizeof(state.vehicles)+sizeof(state.wear)+sizeof(state.usage),
 PAGE_MAX93=BODY93+RAW_MAX93+(RAW_MAX93+7)/8+17+16+1+sizeof(yard102)+1+sizeof(planes102) };
_Static_assert(PAGE_MAX93<=PAGE84,"single-farm record no longer fits");
// Both equipment tables carry a count, even when empty.
_Static_assert(sizeof(YardRig102)==15,"outdoor vehicle record layout");
_Static_assert(sizeof(SparePlane102)==6,"aircraft record layout");
static unsigned yardOffset102,planeOffset102;
static int validPlanes102(const volatile u8*data,unsigned count){
 if(count>PLANE_CAP102-2||JOBS.hangar>144||EXTRA.parked>144)return 0;
 if(JOBS.hangar&&JOBS.hangar==EXTRA.parked)return 0;
 if(!count)return 1;
 if(!JOBS.hangar||!EXTRA.parked)return 0;
 u8 occupied102[145]={0};
 occupied102[JOBS.hangar]=occupied102[EXTRA.parked]=1;
 const volatile SparePlane102*a=(const volatile SparePlane102*)data;
 for(unsigned k=0;k<count;k++){
  unsigned lot=a[k].lot;
  if(!lot||lot>144||a[k].chemical>2||a[k].age>4)return 0;
  if(occupied102[lot]++)return 0;
 }
 return 1;
}
static int validYard102(const volatile u8*data,unsigned count){
 if(count>YARD_CAP102)return 0;
 const volatile YardRig102*rigs=(const volatile YardRig102*)data;
 for(unsigned k=0;k<count;k++){
  const volatile Vehicle*v=&rigs[k].car;
  if(rigs[k].item>7||v->h>6||(v->h&1)||v->x>=96||v->y>=96||v->toX>=96||v->toY>=96)return 0;
  if(rigs[k].item>=5&&((v->h&2)?v->x:v->y)>=95)return 0;
 }
 for(int i=0;i<FIELD_CAP;i++){
  Job*j=&JOB54(i);
  int refs[3]={j->lead.ref,j->tool.ref,j->truck.ref};
  for(int n=0;n<3;n++)if(refs[n]>LEASE_ID){
   unsigned k=refs[n]-YARD_ID102;
   if(k>=count||!rigs[k].item)return 0;
  }
 }
 return 1;
}
static int farmWire93(const volatile u8*src,int id){
 u8*out=packedBank;
 u32 stop=src?read32(src+4):PAGE84,m=src?read32(src+20):N;
 if(m>=8||stop<=BODY93||stop>PAGE84)return 0;
 if(src){
  u32 magic=read32(src+HDR84);
  if(magic!=V81)return (magic==0x4b4d4653u||(magic&0x80000000u))?-1:0;
  baseline93();N=m;state.seq=read32(src+12);
 }else{
  routesDirty=1;
  write32(out,SLOT102);write32(out+12,state.seq);write32(out+16,id);
  write32(out+20,m);write32(out+24,F.cash);write32(out+HDR84,state.magic);
 }
 // Original machinery is stored in global arrays partitioned by scenario.
 // Purchased machinery is already part of the work and more rows.
 unsigned first=fleetOffset[m],num=fleetOffset[m+1]-first;
#define ROW93(member) {(u8*)&state.member[m],sizeof(state.member[m])}
 const struct {u8 *bytes;unsigned len;} spans[]={
  ROW93(f),ROW93(sim),ROW93(works),ROW93(estate),ROW93(cut),ROW93(filled),
  ROW93(pastures),{(u8*)(state.vehicles+outOffset[m]),(outOffset[m+1]-outOffset[m])*sizeof(Vehicle)},
  {state.wear+first,num},{state.usage+first,num},ROW93(offroad),
  ROW93(extra),ROW93(work),ROW93(local),ROW93(addon),ROW93(more),ROW93(books)
 };
#undef ROW93
 _Static_assert(sizeof(spans)/sizeof(spans[0])==17,"revisit S102 payload bound");
 u32 pos=BODY93,h=streamHash((src?src:out)+12,HDR84+4-12);
 for(unsigned i=0;i<sizeof(spans)/sizeof(spans[0]);i++){
  u8*row93=spans[i].bytes;unsigned len=spans[i].len;
  for(unsigned j=0;j<len;){
   if(pos>=stop)return 0;
   u32 where=pos++,mask=src?src[where]:0;
   unsigned step=len-j<8?len-j:8;
   if(mask>>step)return 0;
   for(unsigned k=0;k<step;k++,j++){
    unsigned bit=1u<<k;
    if(src){
     if((mask&bit)&&(pos>=stop||!src[pos]))return 0;
     row93[j]=(mask&bit)?src[pos++]:0;
    }else if(row93[j]){
     if(pos>=stop)return 0;
     mask|=bit;out[pos++]=row93[j];
    }
    h=(h^row93[j])*16777619u;
   }
   if(!src)out[where]=mask;
  }
 }
 if(src){
  if(stop-pos<2)return 0;
  unsigned count=src[pos],next=pos+1+count*sizeof(YardRig102);
  if(next>=stop)return 0;
  unsigned n=src[next];
  if(stop-next!=1+n*sizeof(SparePlane102)||!validPlanes102(src+next+1,n))return 0;
  yardOffset102=pos;planeOffset102=next;
  while(pos<stop)h=(h^src[pos++])*16777619u;
  if(!validYard102(src+yardOffset102+1,count))return 0;
  if(pos!=stop||h!=read32(src+HDR84+4)||F.cash!=read32(src+24)||!valid(&state))return 0;
  state.hash=digest(&state);return 1;
 }
 {
  unsigned len=yardCount102*sizeof(YardRig102);
  if(pos+1+len>stop||!validYard102((const u8*)yard102,yardCount102))return 0;
  out[pos++]=yardCount102;h=(h^yardCount102)*16777619u;
  for(unsigned i=0;i<len;i++){u8 b=((const u8*)yard102)[i];out[pos++]=b;h=(h^b)*16777619u;}
 }
 {
  unsigned len=planeCount102*sizeof(SparePlane102);
  if(pos+1+len>stop||!validPlanes102((const u8*)planes102,planeCount102))return 0;
  out[pos++]=planeCount102;h=(h^planeCount102)*16777619u;
  for(unsigned i=0;i<len;i++){u8 b=((const u8*)planes102)[i];out[pos++]=b;h=(h^b)*16777619u;}
 }
 write32(out+HDR84+4,h);write32(out+4,pos);write32(out+8,streamHash(out+12,pos-12));
 return appendName84(id,pos);
}
// A foreign crop set may not be overwritten.
static int foreign90;
// Four fixed envelopes replace Diablo's two generations. Never index an
// array with a value read back from the bus after it was validated.
// A short record (including the optional name) has erased padding in
// sector zero. Commit that padding last, so a cut after the payload and
// before the sector finishes cannot expose a half-written name. When
// the sector is full the record itself covers the end of the sector.
enum { LABEL90=16, RED_DONE=6 };
static int redHasPadding(u32 length){return length<RED_SECTOR-LABEL90;}
static int redComplete(const volatile u8 *p,u32 length){
 if(!redHasPadding(length))return 1;
 u8 last;
 redCopy(p+RED_SECTOR-1,&last,1);
 return last==RED_DONE;
}
typedef struct {u8 h[4][BODY93];unsigned mask;} RedView;
static void redInspect(RedView *v){
 v->mask=0;
 for(int i=0;i<4;i++){
  const volatile u8*p=page84(i);u8*h=v->h[i];
  redCopy(p,h,BODY93);
  u32 n=read32(h+4);
  if(read32(h)==SLOT102&&n>BODY93&&n<=PAGE84&&read32(h+16)<3&&read32(h+20)<8&&
     redHash(p+12,n-12)==read32(h+8)&&redComplete(p,n))v->mask|=1u<<i;
 }
}
static int redScan(RedView *view){
 RedView next;
 redError=0;
 redInspect(view);
 unsigned seen=view->mask;
 for(int pass=1;pass<=4;pass++){
  redInspect(&next);
  seen|=next.mask;
  if(view->mask==seen&&next.mask==seen){
   if(!redCompare((const u8*)&view->h,(const u8*)&next.h,sizeof next.h)){restore84();return 1;}
   if(pass==4)redError=911;
  }else if(pass==4)redError=910;
  *view=next;
 }
 restore84();return 0;
}
// Decode only a checked RAM snapshot. The compressed rollback and one
// variable-sized farm share the pathfinding workspace and never overlap.
static const u8 *redStage(int pg,const u8*h,unsigned backup){
 u32 n=read32(h+4);
 if(backup>BANK_BYTES||n>BANK_BYTES-backup){redError=916;return 0;}
 u8*out=packedBank+backup;
 for(int pass=0;pass<3;pass++){
  redCopy(page84(pg),out,n);
  if(!redCompare(out,h,BODY93)&&header84(out))return out;
 }
 redError=913;return 0;
}
static int redMatch(int pg,unsigned off,unsigned n){
 const volatile u8*p=page84(pg);
#ifndef HOSTCHECK
 if(off)(void)redByte(p+off-1);
#endif
 return !redCompare(p+off,packedBank+off,n);
}
// The other 64 KiB bank and the other half of this bank are both live
// storage for independent slots. Neither should change during a save.
typedef struct {u32 other,sibling;} RedPeers;
static RedPeers redPeers(int page){
 RedPeers r;
 r.other=redHash(redRead((page>>1)^1),65536);
 r.sibling=redHash(page84(page^1),PAGE84);
 return r;
}
static int redUnchanged(int page,RedPeers before){
 RedPeers after=redPeers(page);
 return before.other==after.other&&before.sibling==after.sibling;
}
static int program84(int page,int n){
 int limit=(n+RED_SECTOR-1)&~(RED_SECTOR-1);
 if(n<=BODY93||limit>PAGE84)return 0;
 u8*data=packedBank;
 for(int i=n;i<limit;i++)data[i]=255;
 if(redHasPadding(read32(data+4)))data[RED_SECTOR-1]=RED_DONE;
 int first=page*(PAGE84/RED_SECTOR);
 RedPeers peers=redPeers(page);
 u32 headerHash=streamHash(data,RED_SECTOR);
 for(int off=RED_SECTOR;off<limit;off+=RED_SECTOR){
  if(redMatch(page,off,RED_SECTOR)&&redMatch(page,off,RED_SECTOR))continue;
  if(!redSector(first+off/RED_SECTOR,data+off))return 0;
 }
 if(streamHash(data,RED_SECTOR)!=headerHash||!header84(data)){redError=914;return 0;}
 if(limit>RED_SECTOR){
  int good=0;
  for(int i=0;i<5&&good<2;i++)
   good=redMatch(page,RED_SECTOR,limit-RED_SECTOR)?good+1:0;
  if(good<2){redError=good?925:922;return 0;}
 }
 if(!redUnchanged(page,peers)){redError=923;return 0;}
 if(!redSector(first,data))return 0;
 // Recover one transient mismatch only on two complete subsequent reads.
 if(!redMatch(page,0,limit)&&(!redMatch(page,0,limit)||!redMatch(page,0,limit))){
  redError=915;return 0;
 }
 if(!redUnchanged(page,peers)){redError=924;return 0;}
 redError=0;
 return 1;
}
// In-memory rollback covers all simulation arrays and their current digest.
// External equipment tables remain untouched until validation succeeds.
static int backup102(void){return packRecord((u8*)&state,sizeof(state));}
static int restoreState102(void){return unpackRecord((u8*)&state,sizeof(state),packedBank)==sizeof(state);}
// Validate every visible page once, including the sole copy of a slot.
// Cache only body-validation results, never the Flash checksum itself:
// holding the same menu open or saving repeatedly should not decompress
// several 160 kB records. No cached result is trusted on actual loading.
typedef struct {u32 format,length,hash;int status;} Checked85;
static Checked85 checked85[4];
static Checked85 checkedPage85(const volatile u8*p,int status){
 return (Checked85){read32(p),read32(p+4),read32(p+8),status};
}
// Read-only previews rely on a checksummed envelope. Never use this
// path to choose a page for erasure. Full verification, including older
// records and foreign CRP protection, is mandatory before any write.
static u8 pending91[3];
static int preview91(void){
 foreign90=0;
 RedView view;if(!redScan(&view))return 0;
 for(int j=0;j<3;j++){entries84[j]=(Entry84){.page=-1};pending91[j]=0;}
 for(int i=0;i<4;i++){
  if(!(view.mask&(1u<<i))){checked85[i].status=0;continue;}
  const u8*p=view.h[i];
  Checked85 key=checkedPage85(p,0),*old=checked85+i;
  int status=old->hash==key.hash&&old->format==key.format&&old->length==key.length?old->status:0;
  if(!status&&read32(p+HDR84)!=V81){foreign90=1;continue;}
  if(status==-1)foreign90=1;
  if(status<0)continue;
  unsigned id=read32(p+16);Entry84*e=entries84+id;u32 seq=read32(p+12);
  if(e->page<0||newerSeq(seq,e->seq)){
   *e=(Entry84){i,seq,read32(p+20),read32(p+24)};pending91[id]=!status;
  }
 }
 restore84();return 1;
}
static int scan84(void){
 int backup=0;foreign90=0;
 RedView view;if(!redScan(&view))return 0;
 Entry84 scanned[3];
 for(int j=0;j<3;j++)scanned[j]=(Entry84){.page=-1};
 for(int i=0;i<4;i++){
  if(!(view.mask&(1u<<i))){checked85[i].status=0;continue;}
  const u8*p=view.h[i];
  Entry84*e=scanned+read32(p+16);
  u32 seq=read32(p+12);
  Checked85 key=checkedPage85(p,0),*old=checked85+i;
  if(!old->status||old->hash!=key.hash||old->length!=key.length||old->format!=key.format){
   if(!backup){
    if(!(backup=backup102())){redError=916;restore84();return 0;}
   }
   const u8*snapshot=redStage(i,p,backup);
   if(!snapshot){restore84();restoreState102();return 0;}
   int status=farmWire93(snapshot,0);key.status=status?status:-2;*old=key;
  }
  if(old->status==-1)foreign90=1;
  if(old->status>0&&(e->page<0||newerSeq(seq,e->seq)))*e=(Entry84){i,seq,read32(p+20),read32(p+24)};
 }
 restore84();
 if(backup&&!restoreState102()){redError=916;return 0;}
 for(int j=0;j<3;j++){pending91[j]=0;entries84[j]=scanned[j];}
 return 1;
}
// A shared serial lets the boot menu pick the last commit even after a
// SAVE AS to another slot. Compare with wraparound, as for duplicate pages.
static int newestSlot105(void){
 int slot=-1;
 for(int i=0;i<3;i++)if(entries84[i].page>=0&&
   (slot<0||newerSeq(entries84[i].seq,entries84[slot].seq)))slot=i;
 return slot;
}
static int redStore(int id){
 foreign90=0;
 if((unsigned)id>=3||!valid(&state)){redError=903;return 0;}
 if(!scan84()||foreign90)return 0;
 int used=0;
 for(int i=0;i<3;i++)if(entries84[i].page>=0)used|=1<<entries84[i].page;
 // Prefer the opposite bank of the current generation, then any spare.
 int previous=entries84[id].page;
 int page=previous<0?0:previous^2;
 if(used&(1<<page))page^=1;
 if(used&(1<<page)){page=0;while(used&(1<<page))page++;}
 u32 seq=state.seq,hash=state.hash;
 int last=newestSlot105();
 state.seq=last<0?0:entries84[last].seq;seal();
 int n=farmWire93(0,id);
 int ok=0;
 if(n>HDR84&&n<=PAGE84){
  checked85[page].status=0;
  ok=program84(page,n);
 }else redError=914;
 restore84();
 if(!ok){state.seq=seq;state.hash=hash;return 0;}
 // program84 verified the entire page against the freshly encoded state.
 checked85[page]=checkedPage85(packedBank,1);
 entries84[id]=(Entry84){page,state.seq,N,F.cash};
 active84=id+1;return 1;
}
static int store84(int id){
 redError=0;foreign90=0;
#ifdef HOSTCHECK
 return redStore(id);
#else
 RedRegs saved;
 if(!redStart(&saved))return 0;
 int ok=redStore(id);
 restore84();redEnd(&saved);
 return ok;
#endif
}
static int recall84(int id){
 if((unsigned)id>=3)return 0;
 int match[4],count=0;
 u32 seq[4];
 RedView view;if(!redScan(&view))return 0;
 for(int i=0;i<4;i++){
  const u8*p=view.h[i];
  if(!(view.mask&(1u<<i))||read32(p+16)!=(u32)id)continue;
  seq[i]=read32(p+12);match[count++]=i;
 }
 restore84();
 if(!count){entries84[id]=(Entry84){.page=-1};return 0;}
 int backup=backup102();if(!backup){redError=916;return 0;}
 while(count){
  int k=0;
  for(int j=1;j<count;j++)if(newerSeq(seq[match[j]],seq[match[k]]))k=j;
  int pg=match[k];match[k]=match[--count];
  const u8*p=redStage(pg,view.h[pg],backup);
  if(!p){restore84();restoreState102();return 0;}
  int status=farmWire93(p,0);
  if(status==1){
   planeCount102=p[planeOffset102];
   for(unsigned j=0;j<planeCount102*sizeof(SparePlane102);j++)((u8*)planes102)[j]=p[planeOffset102+1+j];
   yardCount102=p[yardOffset102];
   for(unsigned j=0;j<yardCount102*sizeof(YardRig102);j++)((u8*)yard102)[j]=p[yardOffset102+1+j];
  }
  checked85[pg]=checkedPage85(p,status?status:-2);
  restore84();
  if(status==-1)foreign90=1;
  if(status==1){
   entries84[id]=(Entry84){pg,seq[pg],N,F.cash};
   active84=id+1;
   invalidateNav();terrainKey=hydroKey=0;menuCached=0;return 1;
  }
 }
 entries84[id]=(Entry84){.page=-1};
 restoreState102();
 return 0;
}
#ifdef HOSTCHECK
static int saveGame(void){return store84(0);}
static int loadGame(void){return recall84(0);}
#endif
