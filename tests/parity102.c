// Inject clock samples in RAM. No cartridge commands or disk saves are used.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void dateCases102(void){
 static const struct {u8 y,m,d,dow; int year0;} cases[]={
  {0x00,0x02,0x29,2,2000}, {0x24,0x02,0x29,4,2024},
  {0x37,0x01,0x01,4,2037}, {0x99,0x12,0x31,4,2099},
  {0x23,0x02,0x29,3,0}, {0x24,0x02,0x30,5,0}, {0x25,0x04,0x31,2,0},
  {0x2a,0x01,0x01,1,0}, {0xa0,0x01,0x01,1,0}, {0x12,0x1f,0x01,1,0},
  {0x12,0x01,0x1d,1,0}, {0x12,0x00,0x01,1,0}, {0x12,0x13,0x01,1,0},
  {0x12,0x01,0x00,1,0}, {0x12,0x01,0x32,1,0}, {0x12,0x01,0x01,7,0}
 };
 for(unsigned j=0;j<sizeof(cases)/sizeof(cases[0]);j++){
  const u8 sample[7]={cases[j].y,cases[j].m,cases[j].d,cases[j].dow,0,0,0};
  assert(validYear102(sample)==cases[j].year0);
  memcpy(rtcDate102,sample,sizeof sample);
  StartClock102 c=startClock102();
  assert(c.year==(unsigned)(cases[j].year0?cases[j].year0:RELEASE_YEAR102));
 }
 // Open buses may read as all zero bits or all one bits.
 for(int j=0;j<2;j++){
  memset(rtcDate102,j?255:0,sizeof rtcDate102);
  clockTicks102=0;
  StartClock102 c=startClock102();
  assert(c.year==RELEASE_YEAR102&&c.seed!=0);
  clockTicks102=6524;
  assert(startClock102().seed==6524);
 }
}
static void checkPresetYears102(void){
 Setup93 s;initialRegion93(&s);
 for(int i=0;i<8;i++){
  selectCell93(&s,regionGridXY93[i][0],regionGridXY93[i][1]);
  int scenario=preset93(s.x,s.y);assert(scenario==i);
  startFarm93(&s,scenario);
  assert(N==i&&!EXTRA.fresh&&year[N]+L.years==1993);
  for(int j=0;j<16;j++){
   assert(LOCAL.history[j][29]==L.market[j]);
   for(int k=0;k<29;k++)assert(!LOCAL.history[j][k]);
  }
 }
}
static void checkStart102(int year0){
 assert(EXTRA.fresh&&year[N]+L.years==year0&&NOW==12&&L.day==0);
 ensureTerrain();
}
static void priceClock102(void){
 u8 first[9216];u16 history[16][30];
 Setup93 a,b;initialRegion93(&a);initialRegion93(&b);
 assert(previewWorld93(&a,10028));assert(previewWorld93(&b,32071));
 // Hold the clock sample fixed while varying the terrain. The known DOS
 // chart fingerprint belongs to clock seed 6524, not either terrain seed.
 memset(rtcDate102,0,sizeof rtcDate102);clockTicks102=6524;
 startFarm93(&a,-1);checkStart102(RELEASE_YEAR102);
 memcpy(first,terrain,sizeof first);memcpy(history,LOCAL.history,sizeof history);
 u32 hash=2166136261u;
 for(int i=0;i<16;i++)for(int j=0;j<30;j++)
  hash=(hash^marketTop98(history[i][j],biology[G(i)][0]))*16777619u;
 assert(hash==0xec3d75aeu);
 startFarm93(&b,-1);checkStart102(RELEASE_YEAR102);
 assert(memcmp(first,terrain,sizeof first)&&!memcmp(history,LOCAL.history,sizeof history));
 // A valid date at midnight changes the year without mixing in time of day.
 const u8 date[7]={0x37,0x01,0x01,4,0,0,0};
 memcpy(rtcDate102,date,sizeof date);
 startFarm93(&a,-1);checkStart102(2037);
 assert(!memcmp(first,terrain,sizeof first)&&!memcmp(history,LOCAL.history,sizeof history));
 // Same preview and same date. Only the timer sample changes at PLAY.
 clockTicks102=12497;
 startFarm93(&a,-1);checkStart102(2037);
 assert(!memcmp(first,terrain,sizeof first)&&memcmp(history,LOCAL.history,sizeof history));
 assert(JOBS.seed0==a.seed&&HOMESITE==a.layout.farm&&TOWNBASE==a.layout.town);
 memcpy(history,LOCAL.history,sizeof history);u16 stream=LOCAL.stream;
 memset(flash84,255,sizeof flash84);memset(checked85,0,sizeof checked85);fail84=0;
 assert(store84(0));
 // Remove the RTC and begin a different farm before loading the saved one.
 memset(rtcDate102,255,sizeof rtcDate102);clockTicks102=321;
 startFarm93(&b,-1);checkStart102(RELEASE_YEAR102);
 assert(memcmp(history,LOCAL.history,sizeof history));
 memset(checked85,0,sizeof checked85);init();
 assert(recall84(0));checkStart102(2037);
 assert(JOBS.seed0==a.seed&&LOCAL.stream==stream);
 assert(!memcmp(first,terrain,sizeof first)&&!memcmp(history,LOCAL.history,sizeof history));
}
int main(void){
 init();dateCases102();
 const u8 date[7]={0x99,0x12,0x31,4,0x17,0x05,0x09};
 memcpy(rtcDate102,date,sizeof date);
 checkPresetYears102();priceClock102();
 puts("Clock: 16 BCD date cases, absent RTC fallback, 8 presets in 1993, 480 DOS bars, independent timer/terrain, year and prices reloaded OK");
 return 0;
}
