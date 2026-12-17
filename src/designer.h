// Cold boot and FILE > NEW GAME use the same region/terrain setup. Nothing
// is playable until the player chooses a scenario, a fresh world or a save.
#include "regiondata93.h"
typedef struct {
 int x,y,row,design,flags,water,ready,seed;
 u8 climate[3],previewSoil;
 Layout54 layout;
} Setup93;
static int preset93(int x,int y){
 for(int i=0;i<8;i++)if(regionGridXY93[i][0]==x&&regionGridXY93[i][1]==y)return i;
 return -1;
}
static void selectCell93(Setup93*s,int x,int y){
 s->x=x;s->y=y;s->ready=0;s->previewSoil=23;
 for(int i=0;i<3;i++)s->climate[i]=regionGrid93[y][x][i];
}
static void initialRegion93(Setup93*s){
 *s=(Setup93){.row=-1,.flags=1};
 selectCell93(s,REGION_DEFAULT_X93,REGION_DEFAULT_Y93);
}
static void moveCell93(Setup93*s,int dx,int dy){
 int x=s->x,y=s->y;
 if(!dx&&!dy)return;
 do{
  x+=dx;y+=dy;
  if((unsigned)x>=18||(unsigned)y>=18)return;
 }while(!regionGrid93[y][x][3]);
 selectCell93(s,x,y);
}
// A preview is kept until GENERATE WORLD is pressed. The thumbnail and the
// actual farm share a seed and the two verified dry sites.
static int previewWorld93(Setup93*s,unsigned seed){
 s->water=s->flags;
 s->seed=(seed&65535)?seed&65535:1;
 for(int i=0;i<4;i++){
  s->ready=planFresh54(0,s->seed,s->water,1000,&s->layout);
  if(s->ready)return 1;
  s->seed=1+(s->seed%65535);
 }
 return 0;
}
static void startFarm93(const Setup93*s,int scenario){
 init();
 N=scenario<0?0:scenario;
 // DOS replaces SSM weather with the selected ODT cell at game start.
 JOBS.climate=128|s->climate[0]|(s->climate[1]<<2)|(s->climate[2]<<4);
 if(scenario<0){
  JOBS.seed0=s->seed;JOBS.flags=s->water;
  installFresh54(s->layout);
  // The initial preview is band 2. PLAY uses the last generated terrain.
  int band=(s->previewSoil-15)/4;
  EXTRA.options=(EXTRA.options&31)|128|(clip(band,3)<<5);
  H.landWet=L.wet=s->climate[0]*4;
 }
 L.wind=windRows93(CLIM)[skyIndex()];L.skySeed=defaults[N][3];newSky(&L,CLIM);
 homeField();running=2;elapsed=0;alert=0;
 // Both scenario and generated farms start with the EDIT window.
 openWindow93(7);render();
}
