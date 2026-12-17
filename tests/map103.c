// Build from the project directory with clang -I. -O1 -fsanitize=undefined
// -fno-sanitize-recover=all qa/map103.c -o /tmp/map103
#define main atlas98_main
#include "atlas98.c"
#undef main

static unsigned image103(int layer){
 // SCEN0 DOS frames map101a and map101d, crop (152,80) 192x192.
 // Ignore the different EDIT extents, H/T glyphs and DOS parcel focus.
 // A thin PROPERTY grid is kept visible at each 8-cell boundary.
 init();mode=ATLAS;layer72=layer;render();liveAtlas(0);
 // Keep historical mask and ground hashes. Test the frame in atlas98.c.
 atlasPaint97();
 unsigned hash=2166136261u,n=0;
 for(int y=0;y<128;y++)for(int x=0;x<128;x++){
  int u=x*3/2,v=y*3/2;
  if((x==47||x==86)&&28<=y&&y<=54)continue;
  if((y==28||y==54)&&47<=x&&x<=86)continue;
  if((84<=x&&x<=92&&31<=y&&y<=39)||(5<=x&&x<=12&&47<=y&&y<=55))continue;
  if(u>=124&&(v==48||v==49||v==92||v==93))continue;
  if((u==124||u==125||u==190||u==191)&&48<=v&&v<=93)continue;
  if(layer==1&&x<11&&y<11)continue;
  hash=(hash^packedBank[atlasPixel97(x,y)])*16777619u;n++;
 }
 assert(n==(layer==1?15817:15938));
 return hash;
}
int main(void){
 assert(image103(1)==0xc21bc8cau);
 assert(image103(4)==0x5cafe150u);
 init();JOBS.flags=1;JOBS.seed0=16801;ensureTerrain();
 unsigned hash=2166136261u;
 for(int p=0;p<9216;p++)hash=(hash^terrain[p])*16777619u;
 assert(hash==0xf113a71bu); // R102, same seed and river
 // The seed was found by searching the complete 16-bit input space for
 // the water mask from DOS terrain102-0 f01080. This tests a reachable
 // river shape, not the DOS clock seed or the other terrain classes.
 unsigned river=2166136261u;
 for(int p=0;p<9216;p++)river=(river^((unsigned)(terrain[p]-39)<30))*16777619u;
 assert(river==0x6d499d9bu);
 int total=0;
 for(int f=0;f<4;f++){
  Setup93 s;initialRegion93(&s);s.flags=f;
  assert(previewWorld93(&s,10028));startFarm93(&s,-1);
  u8 a[9216],b[9216];layer72=4;atlasLevels97(a);
  prepareHydro();atlasLevels97(b);assert(!memcmp(a,b,sizeof a));
  int high=0;
  for(int p=0;p<9216;p++){
   if(wetCell(p)){assert(a[p]==32);continue;}
   int z=terrainSoil103(p),t=terrain[p];
   assert(z>=1&&z<=15);
   if(t>=200)assert(z==4||z==5);
   else if(t>=131)assert(z==t-131&&z>=10);
   else assert(t==bareBase[N]+(z>>2));
   assert(a[p]==4+H.landWet+z);
   if(z>=4)high++;
   total++;
  }
  assert(high);
  assert(store84(0));init();assert(recall84(0));
  layer72=4;atlasLevels97(b);assert(!memcmp(a,b,sizeof a));
 }
 printf("DOS PROPERTY 15817 and WATER 15938 samples, %d generated soil cells and reload OK\n",total);
}
