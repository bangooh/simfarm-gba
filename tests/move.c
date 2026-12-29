// Exercise the same A/B input path as EDIT -> MOVE.
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void pointAt(int x,int y){center(x,y);seek(x,y);}
static void chooseBay(int b,int j){
 pointAt(storageX88(b,j),storageY88(b,j));action(1);
}
static void beginMove(int m){
 init();N=m;mode=MAP;delivery=7;assert(editCursor101()==1);
}
static void pastureSpot(void){
 for(int p=1;p<9216;p++)if(ground(p)&&!kind(p)&&walkable(p/96,p%96)){
  pointAt(p/96,p%96);return;
 }
 assert(0);
}
int main(void){
 memset(flash84,255,sizeof flash84);
 int animals=0,barns=0,rigs=0;
 for(int m=0;m<8;m++){
  beginMove(m);
  for(int j=0;j<H.size;j++){
   beginMove(m);
   int x=AN(j).x,y=AN(j).y,b=barnAt(x,y);
   // A supply or an earlier animal may share this cell in the DOS preset.
   // Pick each up in the real priority order without deleting either.
   int n=H.size;
   while(stationAt(x,y)>=0||animalAt(x,y)!=j){
    int s=stationAt(x,y),other=animalAt(x,y);assert(other>=0);
    pointAt(x,y);action(1);assert(editCursor101()==5);
    pastureSpot();action(1);assert(editCursor101()==1);
    if(s>=0)assert(stationAt(tx,ty)==s);
    else assert(animalAt(tx,ty)==other);
   }
   int k=b<0?-1:storage88(b,x,y);
   if(b>=0){assert(!freecell(b,k)&&!bin54(b,k));barns++;}
   pointAt(x,y);action(1);
   assert(delivery==8+j&&editCursor101()==5&&holdingMove105());
   action(1);assert(editCursor101()==5&&animalAt(x,y)==j);
   action(2);assert(delivery==7&&editCursor101()==1&&animalAt(x,y)==j);
   action(1);pastureSpot();action(1);
   assert(delivery==7&&editCursor101()==1&&animalAt(tx,ty)==j&&animalAt(x,y)!=j&&H.size==n);
   if(b>=0){
    assert(freecell(b,k));
    enterBarn(&AN(j),b);assert(AN(j).flags&4);
    int stall=storage88(b,AN(j).x,AN(j).y);
    chooseBay(b,stall);assert(delivery==8+j&&editCursor101()==5);
    pastureSpot();action(1);
    assert(!(AN(j).flags&4)&&freecell(b,stall)&&animalAt(tx,ty)==j);
   }
   animals++;
  }
  beginMove(m);
  for(int b=0;b<E.stores;b++)if(D(b)[0]>=68)for(int j=0;j<D(b)[3];j++){
   beginMove(m);
   int v=bin54(b,j);if(!v||v>4)continue;
   int qty=Q(v-1),n=equipmentCount102();
   chooseBay(b,j);chooseBay(0,8);
   assert(!held54&&freecell(b,j)&&bin54(0,8)==v&&!space(b,j,v-1));
   chooseBay(0,8);assert(editCursor101()==5);
   chooseBay(b,j);
   assert(!held54&&freecell(0,8)&&bin54(b,j)==v);
   assert(Q(v-1)==qty&&equipmentCount102()==n);rigs++;
  }
 }
 assert(animals==98&&barns==7&&rigs==30);
 delivery=BUY_STORE101;assert(editCursor101()==4);
 delivery=300;assert(editCursor101()==1);
 printf("MOVE: %d animals including %d barn cows, %d preset machine returns OK\n",animals,barns,rigs);
}
