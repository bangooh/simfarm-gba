// Compile with -I pointing at the generated engine and data headers.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static int tileAt(int x,int y){
 center(x,y);seek(x,y);render();return view[(y-Y)*32+x-X];
}
static int freeSpot(void){
 for(int p=1;p<9216;p++)
  if(ground(p)&&!kind(p)&&walkable(p/96,p%96))return p;
 assert(0);return -1;
}
static void hand(int x,int y,int key){
 center(x,y);seek(x,y);deliveryKey(key,0);
}
static int ghosts,blocked,moved,occupiedStarts;
// Some scenarios start with an animal standing in the trough. The hand
// must reject that destination until the animal steps away.
static void vacate(int x,int y){
 int k=animalAt(x,y);
 if(k>=0){
  int cell=freeSpot();
  AN(k).x=cell/96;AN(k).y=cell%96;
 }
}
static void checkMove(int i,int original){
 Supply before=H.feeders[i];
 int x=before.x,y=before.ytype,p=freeSpot(),a=p/96,b=p%96;
 int tile=before.qty?176:175;
 delivery=7;
 assert(stationAt(x,y)==i&&tileAt(x,y)==tile);
 hand(x,y,1);assert(held54==401+i);
 hand(x,y,1);assert(held54==401+i&&stationAt(x,y)==i);
 hand(a,b,2);assert(!held54&&stationAt(x,y)==i&&stationAt(a,b)<0);
 hand(x,y,1);hand(a,b,1);
 assert(!held54&&stationAt(x,y)<0&&stationAt(a,b)==i);
 assert(tileAt(a,b)==tile&&H.feeders[i].qty==before.qty);
 int old=tileAt(x,y);
 ghosts+=old==175||old==176;
 moved+=original;
 int animal=animalAt(x,y);
 if(animal>=0){
  occupiedStarts++;
  hand(a,b,1);hand(x,y,1);
  assert(held54==401+i&&stationAt(a,b)==i&&stationAt(x,y)<0);
  hand(x,y,2);vacate(x,y);
 }
 if(!ground(x*96+y)){blocked++;return;}
 hand(a,b,1);hand(x,y,1);
 assert(!held54&&stationAt(x,y)==i&&stationAt(a,b)<0);
 assert(tileAt(x,y)==tile&&H.feeders[i].qty==before.qty);
 if(animal>=0){AN(animal).x=x;AN(animal).y=y;}
 assert(tileAt(a,b)!=175&&tileAt(a,b)!=176);
}
int main(void){
 memset(flash84,255,sizeof flash84);
 for(int m=0;m<8;m++){
  init();N=m;mode=MAP;delivery=7;
  for(int i=0;i<96;i++){
   Supply s=H.feeders[i];
   if(s.ytype>=128||(!s.x&&!s.ytype&&!s.qty))continue;
   checkMove(i,1);
  }
  int p=freeSpot();delivery=6;F.cash=100000;
  hand(p/96,p%96,1);int j=stationAt(p/96,p%96);assert(j>=0);
  checkMove(j,0);H.feeders[j].qty=0;checkMove(j,0);
 }
 printf("Original %d, purchased 8 full + 8 empty, ghosts %d, blocked returns %d\n",moved,ghosts,blocked);
 printf("Animal-occupied cells checked: %d\n",occupiedStarts);fflush(stdout);assert(moved==69&&!ghosts&&!blocked);
 return 0;
}
