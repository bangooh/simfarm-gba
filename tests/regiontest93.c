// After generating the ROM headers, run
// clang -O1 -fsanitize=undefined -fno-sanitize-recover=all regiontest93.c -o /tmp/regiontest93 && /tmp/regiontest93
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// FNV-1a over the 720 weather bytes from each DOS .SFM immediately after
// USE THIS REGION (offset 132804, 240 weekly wind/rain/temperature triples).
// Rows 0..7 are yellow markers. The last four are generated farms.
static const struct { u8 x,y; u32 hash; } dosStarts[]={
 {0,8,0xb09edbaf},{1,11,0xb09edbaf},{1,3,0xd77aac3d},{3,6,0x3ec9f43b},
 {9,7,0xdb18b0e3},{11,6,0xb73a5c5e},{13,11,0xfc836126},{15,8,0x25f06390},
 {2,8,0xc68d49f1},{17,2,0xc5c30396},{7,13,0x38924420},{7,9,0x8c1fe278}
};
static u32 hashByte93(u32 h,u8 v){return (h^v)*16777619u;}

static u32 climateTest93(const u8 *v){
 int climate=CLIM;
 assert(v[0]<4&&v[1]<4&&v[2]<4);
 assert(climate==(128|v[0]|(v[1]<<2)|(v[2]<<4)));
 const u8 *rain=rainRows93(climate),*temp=tempRows93(climate),*wind=windRows93(climate);
 u32 h=2166136261u;
 for(int weekIndex=0;weekIndex<240;weekIndex++){
  assert(rain[weekIndex]==rain93[v[0]][weekIndex]);
  assert(temp[weekIndex]==temp93[v[1]][weekIndex]);
  assert(wind[weekIndex]==wind93[v[2]][weekIndex]);
  h=hashByte93(hashByte93(hashByte93(h,wind[weekIndex]),rain[weekIndex]),temp[weekIndex]);
 }
 assert(temperature(NOW)==temp[skyIndex()]&&L.wind==wind[skyIndex()]);
 u16 rng=defaults[N][3];
 assert(L.sky==skyWeek(skyIndex(),climate,&rng)&&L.skySeed==rng);
 return h;
}

static void buttonsTest93(void){
 int n=N,profile=CLIM,day=L.day;
 assert(mode==MAP&&ui&&!sheet&&!editClosed102&&running==2);
 action(8);action(16);action(16);action(16);action(1);
 assert(mode==ATLAS&&!atlasFocus98&&layer72==0);
 // Shoulder buttons in the atlas change the overlay, not the farm.
 action(256);assert(mode==ATLAS&&N==n&&layer72==1);
 action(512);assert(mode==ATLAS&&N==n&&layer72==0);
 action(2);assert(mode==PAUSE);action(2);assert(mode==MAP&&running==2);
 action(8);assert(mode==PAUSE&&!tab&&!drop);
 for(int area=0;area<3;area++){
  for(int key=256;key<=512;key*=2){
   action(key);
   assert(mode==PAUSE&&N==n&&CLIM==profile&&L.day==day&&running==2);
   assert(tab==(area>0)&&drop==(area==2));
  }
  if(area==0)action(64); // FILE tab
  if(area==1)action(1);  // FILE menu
 }
 action(8);assert(mode==MAP&&N==n&&running==2);
}

static void previewTest93(const Setup93 *s){
 assert(EXTRA.fresh&&!N&&E.fields==0&&F.cash==40000);
 assert(EXTRA.house==s->layout.farm&&EXTRA.hub0==s->layout.town);
 assert(JOBS.flags==s->water&&JOBS.seed0==s->seed);
 assert(H.landWet==4*s->climate[0]&&L.wet==H.landWet);
}

static void gridTest93(void){
 static const int dx[]={1,-1,0,0},dy[]={0,0,-1,1};
 Setup93 queue[18*18];
 u8 visited[18][18]={{0}};
 initialRegion93(queue);
 assert(queue[0].x==2&&queue[0].y==8&&queue[0].flags==1&&queue[0].row<0);
 visited[8][2]=1;
 int cells=1;
 for(int i=0;i<cells;i++)for(int d=0;d<4;d++){
  Setup93 p=queue[i];
  moveCell93(&p,dx[d],dy[d]);
  assert((unsigned)p.x<18&&(unsigned)p.y<18&&regionGrid93[p.y][p.x][3]);
  assert(!memcmp(p.climate,regionGrid93[p.y][p.x],3));
  if(!visited[p.y][p.x]){
   visited[p.y][p.x]=1;
   queue[cells++]=p;
  }
 }
 // DOS screenshots were captured in alternating row order, from north
 // to south. Divide each of the 534 measured bar widths by 32 pixels.
 u32 bars=2166136261u;
 for(int y=0;y<18;y++)for(int i=0;i<18;i++){
  int x=(y&1)?17-i:i;
  const u8 *c=regionGrid93[y][x];
  assert(visited[y][x]==c[3]);
  if(c[3])for(int j=0;j<3;j++)bars=hashByte93(bars,c[j]);
 }
 assert(cells==178&&bars==0x4e1b3396);
 int presets=0,checked=0;
 for(int i=0;i<cells;i++){
  Setup93 *p=&queue[i];int sc=preset93(p->x,p->y);
  if(sc>=0){
   assert(sc<8&&dosStarts[sc].x==p->x&&dosStarts[sc].y==p->y);
   presets++;
  }else assert(previewWorld93(p,3000+i)&&p->ready);
  startFarm93(p,sc);
  if(sc<0)previewTest93(p);
  else assert(N==sc&&!EXTRA.fresh&&E.fields==count[sc]&&F.cash==startCash[sc]);
  u32 h=climateTest93(p->climate);
  for(unsigned j=0;j<sizeof(dosStarts)/sizeof(*dosStarts);j++)
   if(p->x==dosStarts[j].x&&p->y==dosStarts[j].y){
    assert(h==dosStarts[j].hash);
    checked++;
   }
  buttonsTest93();
 }
 assert(presets==8&&checked==12);
 printf("%d cells, %d presets, %d generated, %d DOS weather digests, initial EDIT, MAP and L/R OK\n",
        cells,presets,cells-presets,checked);
}

static void designTest93(void){
 Setup93 p;initialRegion93(&p);
 int masks[4];
 for(int water=0;water<4;water++){
  p.flags=water;
  assert(previewWorld93(&p,10028)&&p.water==water&&p.ready);
  u8 preview[96*96];
  memcpy(preview,terrain,sizeof(preview));
  for(int c=0;c<64;c++){
   for(int j=0;j<3;j++)p.climate[j]=(c>>(2*j))&3;
   startFarm93(&p,-1);previewTest93(&p);climateTest93(p.climate);
   ensureTerrain();assert(!memcmp(preview,terrain,sizeof(preview)));
  }
  masks[water]=0;
  for(int j=0;j<96*96;j++)masks[water]+=wetCell(j);
  assert(water?masks[water]>0:masks[water]==0);
  for(int prev=0;prev<water;prev++)assert(masks[prev]!=masks[water]);
 }
 printf("64 weather combinations x 4 water options, unchanged previews and water counts %d/%d/%d/%d OK\n",
        masks[0],masks[1],masks[2],masks[3]);
}
// DOS DESIGN generates four rainfall bands. Moving a slider without
// GENERATE must not repaint the last preview when the farm starts.
static void terrain102(void){
 unsigned inspected=0;
 memset(flash84,255,sizeof flash84);init();baseline93();
 for(int flags=0;flags<4;flags++){
  u8 ref[9216],dry[1152],flood[9216];int h=0,t=0;
  for(int band=0;band<4;band++){
   Setup93 s;initialRegion93(&s);assert(s.previewSoil==23);
   s.flags=flags;s.previewSoil=15+band*4;
   assert(previewWorld93(&s,10028));
   s.climate[0]=(band+1)&3;
   startFarm93(&s,-1);prepareHydro();
   assert(soilBand102()==s.previewSoil);
   assert(H.landWet==s.climate[0]*4);
   if(!band){
    memcpy(ref,terrain,9216);memcpy(dry,dryGenerated,1152);memcpy(flood,floodGenerated,9216);
    h=HOMESITE;t=TOWNBASE;
   }
   EXTRA.options|=31;
   int n=0;
   for(int pass=0;pass<2;pass++){
    prepareHydro();
    assert(!memcmp(ref,terrain,9216)&&!memcmp(dry,dryGenerated,1152)&&!memcmp(flood,floodGenerated,9216));
    assert(HOMESITE==h&&TOWNBASE==t&&soilBand102()==s.previewSoil&&(EXTRA.options&31)==31);
    for(int p=0;p<9216;p++){
     int v=ref[p],x=p/96,y=p%96;
     if((unsigned)(v-21)<4&&!owner(parcelIndex(x,y))&&!reclaimed(p)&&!workAt(p)){
      assert(workTile(x,y)==s.previewSoil+v-21);n++;
     }
     assert(wetCell(p)==((unsigned)(v-39)<30));
    }
    if(!pass){
     assert(store84(0));init();assert(recall84(0));
    }
   }
   assert(n>0);inspected+=n;
  }
 }
 // An R101 save has no saved band and must render the original soil.
 EXTRA.options&=31;assert(store84(0));init();assert(recall84(0)&&soilBand102()==21);
 for(int i=0;i<8;i++){init();N=i;assert(!EXTRA.fresh&&soilBand102()==bareBase[N]);}
 printf("Terrain: %u EDIT checks before/after reload, 16 band/water pairs, dry/flood caches, legacy soil and 8 presets OK\n",inspected);
}
int main(void){
 init();
 gridTest93();
 designTest93();
 terrain102();
 return 0;
}
