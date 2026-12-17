#define HOSTCHECK
#include "main.c"
#include <stdio.h>
#include <assert.h>
#include <string.h>

static void read97(int f,int x,int y,int drought,int id){
 N=f;HAZ[2]=drought;mode=MAP;center(x,y);seek(x,y);render();action(1);
 assert(mode==EXAM72&&inspectId72==id);
 assert(((unsigned)(examTile72-39)<30)==(id==1));
 examineKeys96(0,0);assert(mode==MAP);
}
static void march97(int key,int n){
 for(int j=0;j<n;j++){
  action(key);
  u16 fast[640];memcpy(fast,view,sizeof(view));
  assert(mode==MAP&&!groundStep97);
  render();
  assert(!memcmp(fast,view,sizeof(view)));
 }
}
static void field97(void){
 for(int f=0;f<8;f++){
  init();N=f;homeField();render();
  for(int k=0;k<2;k++){
   HAZ[2]=k;render();
   march97(32,21);march97(128,14);march97(16,21);march97(64,14);
   action(4);
  }
 }
}
int main(void){
 init();
 read97(0,36,35,0,1);read97(0,36,35,1,0);
 assert(examTile72==28);read97(0,35,35,1,1);
 assert(examTile72==65||examTile72==66);
 read97(0,36,35,0,1);
 read97(7,63,40,0,1);read97(7,64,40,0,1);
 read97(7,65,40,0,0);read97(7,66,40,0,0);
 init();
 int dried=0,shore=0;
 for(int f=0;f<8;f++){
  N=f;HAZ[2]=1;
  for(int p=0;p<9216;p++){
   int b=baseAt(p),x=p/96,y=p%96;
   if((unsigned)(b-39)>=30||!wetCell(p))continue;
   int t=waterTile97(p,b);
   if(dryAt(p)){assert(t==28&&!presentWater97(p));dried++;continue;}
   int m=0;
   if(x>0&&!presentWater97(p-96))m|=1;
   if(y<95&&!presentWater97(p+1))m|=2;
   if(x<95&&!presentWater97(p+96))m|=4;
   if(y>0&&!presentWater97(p-1))m|=8;
   assert(t==coast[m]||(m!=15&&t==coast[m]+1));shore++;
  }
 }
 field97();
 printf("Water: 8 scenarios, %d dry tiles, %d remaining water checks, DOS pump and SCEN7. 1120 cached cursor/scroll frames match full repaint.\n",dried,shore);
 return 0;
}
