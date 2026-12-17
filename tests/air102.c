#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>
static void ports102(int n){
 for(int i=0;i<144;i++)JOBS.zone[i]=i<n?166:255;
}
static void select102(int lot){
 tx=(lot-1)/12*8+5;ty=(lot-1)%12*8+6;
 assert(parkedPlane101()&&JOBS.hangar==lot&&jet.screen==1);
 jet.screen=0;
}
static void buy102(int n){
 for(int i=0;i<n;i++){
  event72=0;buyPlane101();
  assert(event72==29&&JOBS.hangar==i+1);
  JOBS.fuel=10+i;JOBS.tank=20+i;JOBS.damage=30+i;JOBS.chemical=i%3;EXTRA.planeAge=i%5;
 }
}
static void maximum102(int scen,int n){
 init();N=scen;F.cash=1000000;ports102(142);
 assert(equipmentCount102()==126-n);
 buy102(n);int cash=F.cash;
 buyPlane101();assert(event72==19&&cash==F.cash&&aircraftCount102()==n);
 assert(equipmentFull102()&&listEntry(-1)==126);
 assert(store84(2));init();assert(recall84(2)&&aircraftCount102()==n);
 for(int i=0;i<n;i++){
  select102(i+1);assert(JOBS.fuel==10+i&&JOBS.tank==20+i&&JOBS.damage==30+i);
  assert(JOBS.chemical==i%3&&EXTRA.planeAge==i%5);
 }
}
int main(void){
 init();for(unsigned j=0;j<sizeof flash84;j++)flash84[j]=255;
 ports102(4);buy102(4);assert(aircraftCount102()==4&&F.cash==16000);
 buyPlane101();assert(event72==19&&F.cash==16000);
 select102(1);assert(JOBS.fuel==10);
 assert(store84(0));yard102[0]=(YardRig102){.item=1};yardCount102=1;
 assert(store84(1));init();assert(recall84(1)&&planeCount102==2&&yardCount102==1);
 assert(recall84(0)&&planeCount102==2&&!yardCount102);
 int id=PLANE_ID102,lot=planes102[0].lot;
 assert(assetType(id)==7&&assetGrade95(id)==machineGrade95(planes102[0].damage));
 assert(quoteAsset(id)==saleValue(7,planes102[0].damage));
 sellAsset97(id,quoteAsset(id));assert(!occupiedAirport102(lot)&&aircraftCount102()==3);
 buyPlane101();assert(JOBS.hangar==lot&&aircraftCount102()==4);
 tx=ty=95;landJet();assert(!occupiedAirport102(lot)&&aircraftCount102()==3);
 planes102[0].damage=254;planes102[0].age=4;fleetWeek();
 assert(aircraftCount102()==2&&F.bought[7]==2&&!planeCount102);
 assert(store84(2));assert(recall84(0)&&planeCount102==2);
 // Corrupt the final aircraft lot in the mixed save, retaining a valid outer checksum.
 u8*page=flash84+entries84[1].page*PAGE84;
 unsigned len=read32(page+4);
 page[len-sizeof(SparePlane102)]=145;write32(page+8,streamHash(page+12,len-12));
 planes102[0].fuel=211;
 assert(!recall84(1)&&!yardCount102&&planeCount102==2&&planes102[0].fuel==211);

 assert(recall84(2)&&!planeCount102);
 JOBS.hangar=EXTRA.parked=1;assert(!store84(2));
 assert(recall84(2)&&JOBS.hangar!=EXTRA.parked);
 maximum102(0,77);maximum102(1,126);
 printf("AIRCRAFT: 4 airports, duplicate airport rejection, selection, sale, crash, wear, combined saves, equipment cap (49+77 and 0+126) OK. S102 bound %d\n",PAGE_MAX93);
}
