// Host-only tests. Writes operate exclusively on the in-memory flash84 array.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Save clean93,expected93,scratch93;
static u8 old93[sizeof(flash84)],buf93[PAGE84];
static unsigned seed93=34;
static u32 next93(void){
 seed93^=seed93<<13;seed93^=seed93>>17;seed93^=seed93<<5;return seed93;
}
static void boot93(void){
 memset(checked85,0,sizeof checked85);fail84=0;init();
}
static void empty93(void){
 memset(flash84,255,sizeof flash84);boot93();baseline93();clean93=state;
}
static void copyFarm93(Save*dst,Save*src,int m){
#define ROW(member) memcpy(&dst->member[m],&src->member[m],sizeof dst->member[m])
 ROW(f);ROW(sim);ROW(works);ROW(estate);ROW(cut);ROW(filled);ROW(pastures);
 ROW(extra);ROW(work);ROW(local);ROW(addon);ROW(more);ROW(books);ROW(offroad);
#undef ROW
 for(int i=outOffset[m];i<outOffset[m+1];i++)dst->vehicles[i]=src->vehicles[i];
 for(int i=fleetOffset[m];i<fleetOffset[m+1];i++){dst->wear[i]=src->wear[i];dst->usage[i]=src->usage[i];}
 dst->map=m;dst->seq=src->seq;dst->hash=digest(dst);
}
static void populate93(void){
 for(N=0;N<8;N++){
  F.cash=110001+N*333;L.income=1000+N;
  E.store[0][4]=900+N;H.debt=500+N;
  state.offroad[N]=3+N;EXT.pot=3000+N;JOBS.due=129+N;LOCAL.history[0][1]=32+N;
  EXTRA.ledger[0][1]=1500+N;MORE.rainDays[1]=42+N;BOOK81.machines=33+N;
  H.size=255;
  for(int i=0;i<255;i++)
   AN(i)=(Animal){next93(),next93()%96,next93()%96,next93()%4,next93()%8,next93(),next93(),next93(),next93(),next93(),next93()};
  for(int i=0;i<2304;i++)state.works[N][i]=next93();
  for(int i=0;i<1152;i++){state.cut[N][i]=next93();state.filled[N][i]=next93();}
  for(int i=outOffset[N];i<outOffset[N+1];i++){state.vehicles[i].x=(i+15)%96;state.vehicles[i].hist[3]=next93();}
  for(int i=fleetOffset[N];i<fleetOffset[N+1];i++){state.wear[i]=next93();state.usage[i]=next93();}
 }
 N=0;assert(valid(&state));
}
static void roundtrips93(void){
 for(int m=0;m<8;m++){
  empty93();N=m;int id=m%3;
  strcpy(label90[id],"ORCHARD");
  assert(store84(id));int pg=entries84[id].page;
  const u8*p=flash84+pg*PAGE84;
  unsigned small=read32(p+4);assert(read32(p)==SLOT102&&header84(p));
  // No unrelated cash, ledger, livestock or machinery can affect stored bytes.
  memcpy(buf93,p,small+LABEL90);expected93=state;
  for(int k=0;k<8;k++)if(k!=m){
   state.f[k].cash^=0x12345u;
   memset(&state.sim[k].beds,0xee,sizeof state.sim[k].beds);
   state.books[k].losses=87;
   memset(&state.more[k].herd,0xa5,sizeof state.more[k].herd);
   for(int j=outOffset[k];j<outOffset[k+1];j++)state.vehicles[j].x=90;
   for(int j=fleetOffset[k];j<fleetOffset[k+1];j++)state.usage[j]=11;
  }
  assert(farmWire93(NULL,id)==(int)(small+LABEL90));
  assert(!memcmp(buf93,packedBank,small+LABEL90));state=expected93;
  populate93();N=m;expected93=clean93;copyFarm93(&expected93,&state,m);
  state=expected93;assert(valid(&state)&&store84(id));expected93=state;
  pg=entries84[id].page;p=flash84+pg*PAGE84;
  unsigned full=read32(p+4);
  assert(full+LABEL90<=PAGE_MAX93);boot93();assert(preview91()&&entries84[id].farm==(u32)m);
  assert(recall84(id)&&active84==id+1&&N==(u32)m&&state.seq==2);
  assert(!memcmp(&state,&expected93,sizeof state));
  readName90(id);assert(!strcmp(label90[id],"ORCHARD"));
  printf("SCEN%d: initial %u B, 255 animals + noise %u B, round trip and isolation OK\n",m,small,full);
 }
 memset(&state,255,sizeof state);N=0;JOBS.hangar=1;EXTRA.parked=2;for(int i=0;i<FIELD_CAP;i++)JOB54(i).lead.ref=JOB54(i).tool.ref=JOB54(i).truck.ref=LEASE_ID;
 int largest=farmWire93(NULL,0);assert(largest>0&&largest<=PAGE_MAX93);
 printf("Nonzero synthetic payload %d B, conservative bound incl. name %d/%d B\n",largest,PAGE_MAX93,PAGE84);
}
static void rehash93(u8*p){write32(p+8,streamHash(p+12,read32(p+4)-12));}
static void recovery93(void){
 empty93();
 for(int i=0;i<3;i++){N=i;F.cash=44000+i;assert(store84(i));}
 N=6;F.cash=80000;scratch93=state;
 for(int i=0;i<48;i++){
  fail84=i==0?1:i==1?PAGE84:1+next93()%4096;
  assert(!store84(i%3));fail84=0;assert(!memcmp(&state,&scratch93,sizeof state));
 }
 for(int i=0;i<3;i++){assert(recall84(i));assert(F.cash==44000u+i&&N==(unsigned)i);}
 int first=entries84[0].page;N=7;F.cash=87654;assert(store84(0));
 u8*p=flash84+entries84[0].page*PAGE84;memcpy(buf93,p,PAGE84);
 for(int i=0;i<5;i++){
  memcpy(p,buf93,PAGE84);
  if(!i)p[32]^=1;
  if(i==1)write32(p+4,read32(p+4)-1);
  if(i==2)write32(p+20,6);
  if(i==3)write32(p+24,F.cash+1);
  if(i==4)p[BODY93+1]=0;
  rehash93(p);assert(header84(p));boot93();F.cash=320440;scratch93=state;
  assert(scan84()&&!memcmp(&scratch93,&state,sizeof state));
  assert(entries84[0].page==first&&recall84(0)&&F.cash==44000&&N==0);
 }
 memcpy(p,buf93,PAGE84);write32(p+HDR84,0x8000abcd);rehash93(p);
 boot93();assert(preview91()&&foreign90);memcpy(old93,flash84,sizeof old93);
 assert(!store84(1)&&foreign90&&!memcmp(old93,flash84,sizeof old93));
 assert(recall84(1)&&F.cash==44001);
 puts("48 interrupted writes, 5 invalid bodies with rehashed envelope, duplicate fallback + foreign CRP guard OK");
}
static void version102(void){
 empty93();assert(store84(0));
 u8*p=flash84+entries84[0].page*PAGE84;
 assert(!memcmp(p,"S102",4));
 u32 end=read32(p+4);assert(!p[end-2]&&!p[end-1]);
 memcpy(p,"SF93",4);boot93();
 assert(preview91()&&entries84[0].page<0&&!recall84(0));
 assert(newerSeq(0,0xffffffffu)&&!newerSeq(0xffffffffu,0));
 puts("S102: required empty tables, SF93 excluded and rollover ordering OK");
}
static void custom93(void){
 empty93();
 for(int i=0;i<4;i++){
  Setup93 s;initialRegion93(&s);s.flags=i;
  s.climate[0]=i;s.climate[1]=3-i;s.climate[2]=(i+1)&3;
  assert(previewWorld93(&s,2000+i));startFarm93(&s,-1);
  assert(EXTRA.fresh&&JOBS.flags==i&&JOBS.climate>=128&&valid(&state));
  assert(store84(i%3));expected93=state;boot93();
  assert(recall84(i%3)&&!memcmp(&expected93,&state,sizeof state));
 }
 puts("Four designed farms with distinct water flags and custom climates OK");
}
static void quit100(void){
 empty93();desktop();action(128);action(1);action(64);action(1);
 assert(quitAsk90&&quitChoice100==1);
 action(1);assert(mode==PAUSE&&!quitAsk90&&!title90);
 action(1);action(32);action(1);assert(mode==LOAD&&writing84&&saveQuit100);
 action(2);assert(mode==PAUSE&&quitAsk90&&!saveQuit100&&!title90);
 action(32);action(1);fail84=1;action(1);
 assert(mode==LOAD&&saveQuit100&&error84==2&&!title90);
 fail84=0;action(1);assert(title90==1&&!saveQuit100&&active84);
 boot93();assert(scan84()&&recall84(0));
 desktop();action(128);action(1);action(64);action(1);action(16);
 memcpy(old93,flash84,sizeof flash84);action(1);
 assert(title90==1&&!memcmp(old93,flash84,sizeof flash84));
 puts("QUIT: cancel, back, write failure, retry, restart, reload and no-save flash comparison OK");
}
static void slotSelection105(void){
 empty93();assert(store84(1));
 fileSlots93(SAVEAS93);assert(mode==LOAD&&writing84&&pick84==0);
 action(2);
 desktop();action(128);action(1);action(64);action(1);action(32);action(1);
 assert(mode==LOAD&&saveQuit100&&pick84==1&&!confirm84);
 memcpy(old93,flash84,sizeof flash84);
 action(1);assert(confirm84&&!title90&&!memcmp(old93,flash84,sizeof flash84));
 action(2);assert(!confirm84&&pick84==1&&!memcmp(old93,flash84,sizeof flash84));
 F.cash=43001;action(1);action(1);assert(title90==1&&!saveQuit100);
 boot93();fileSlots93(LOAD93);
 assert(pick84==1&&entries84[0].page<0&&entries84[1].cash==43001);
 assert(recall84(1)&&state.seq==2);
 // A new slot must outrank a repeatedly saved slot. Loading the older
 // farm and saving it again must also win, independent of slot number.
 assert(store84(2)&&state.seq==3);
 boot93();fileSlots93(LOAD93);assert(pick84==2);
 assert(recall84(1)&&store84(1)&&state.seq==4);
 boot93();fileSlots93(LOAD93);assert(pick84==1);
 flash84[entries84[1].page*PAGE84+8]^=1;
 boot93();fileSlots93(LOAD93);assert(pick84==2);
 entries84[1].seq=0xffffffffu;entries84[2].seq=0;
 assert(newestSlot105()==2);
 puts("QUIT prefers current slot, overwrite confirmation, chronological LOAD, bad page fallback and rollover OK");
}
int main(void){
 quit100();slotSelection105();
 roundtrips93();recovery93();version102();custom93();
 return 0;
}
