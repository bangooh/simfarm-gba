#define main legacyMapMain
#include "atlas98.c"
#undef main
int main(void){
 int total=0;
 init();
 for(int band=0;band<4;band++)for(int water=0;water<4;water++){
  Setup93 s;initialRegion93(&s);s.flags=water;s.previewSoil=15+4*band;
  assert(previewWorld93(&s,10028));startFarm93(&s,-1);
  const u16 *g=(const u16*)(packedBank+ATLAS_BG97);
  liveAtlas(0);
  for(int i=0;i<9216;i++){
   int x=i/96,y=i%96;
   if(owner(parcelIndex(x,y))||reclaimed(i)||workAt(i))continue;
   if((unsigned)(terrain[i]-21)<4){
    assert(g[i]==workTile(x,y)&&g[i]==s.previewSoil+terrain[i]-21);total++;
   }
  }
  atlasFocus98=0;
  for(int q=1;q<=9;q++){layer72=q%9;liveAtlas(1);}
  for(int i=0;i<9216;i++)if((unsigned)(terrain[i]-21)<4&&!owner(parcelIndex(i/96,i%96))&&!reclaimed(i)&&!workAt(i))assert(g[i]==s.previewSoil+terrain[i]-21);
 }
 printf("%d original terrain tiles agree in preview, EDIT, atlas and after nine switches\n",total);
 return 0;
}
