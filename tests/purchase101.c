#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

// Follow the real START -> BUY path, then use only map keys to reach storage.
static void choosePurchase101(int id){
 int tab0=id<7?BUY_MACHINERY:id>=25?BUY_CROPS:BUY_SUPPLIES;
 int choice=id<7?id:id>=25?id-25:id-21;
 action(8);assert(mode==PAUSE&&!win);
 action(1);assert(mode==CATALOG&&buyTab==BUY_ANIMALS);
 for(int t=BUY_ANIMALS;t!=tab0;t+=tab0<BUY_ANIMALS?-1:1)action(tab0<BUY_ANIMALS?64:128);
 for(int j=0;j<choice;j++)action(16);
 assert(mode==CATALOG&&buyTab==tab0&&buyIndex()==id);
}
static void walkTo101(int x,int y){
 for(int n=0;n<192&&(tx!=x||ty!=y);n++){
  action(tx<x?16:tx>x?32:ty<y?128:64);
  assert(mode==MAP&&!sheet);
 }
 assert(tx==x&&ty==y);
}
static void reachSlot101(int b,int j){
 walkTo101(storageX88(b,j),storageY88(b,j));
 assert(hitDepot()==b&&cell54(b)==j);
}
static void placement101(int id){
 assert(mode==MAP&&!sheet&&delivery==BUY_STORE101&&buyIndex()==id);
 assert(editCursor101()==4);
}
static void buyTwice101(int id){
 init();running=2;elapsed=12345;
 // SCEN0 has two empty large sheds. The first two columns can each
 // accommodate a two-cell harvester, trailer or truck.
 assert(D(0)[0]==67&&space(0,0,id)&&space(0,3,id));
 int account=id<7?7:id>=25?5:6,qty=Q(id),price0=P(id);
 u32 cash=F.cash,expense=L.expense,ledger=EXTRA.ledger[0][account];
 assert(price0>0&&cash>=2u*price0);
 choosePurchase101(id);action(1);placement101(id);
 action(2);assert(mode==CATALOG&&!delivery&&buyIndex()==id&&running==2&&elapsed==12345);
 assert(F.cash==cash&&L.expense==expense&&Q(id)==qty);
 action(1);placement101(id);
 // Clicking on a planted field must not silently buy into a different shed.
 walkTo101(FIELD54(0)[0]+4,FIELD54(0)[1]+4);
 assert(hitDepot()<0);action(1);placement101(id);
 assert(alert==(id<7?13:5)&&F.cash==cash&&Q(id)==qty&&L.expense==expense);
 for(int n=1;n<=2;n++){
  int j=(n-1)*3;
  reachSlot101(0,j);placement101(id);assert(open54()==0);
  int span=space(0,j,id);assert(span==((id>=4&&id<7)?2:1));
  action(1);placement101(id);
  assert(F.cash==cash-n*price0&&Q(id)==qty+n&&L.expense==expense+n*price0);
  assert(EXTRA.ledger[0][account]==ledger+n*price0);
  assert(BIN(0)[j]==id+1&&BIN(0)[j+span-1]==id+1);
  if(id<7){
   assert(purchasedMachine87(j)&&MATE(j)==span&&!WEAR(j)&&!USAGE(j));
   assert(machinePrice(213+j)==price0);
   if(span>1)assert(!purchasedMachine87(j+1));
  }
 }
 action(2);assert(mode==CATALOG&&!delivery&&buyIndex()==id);
 assert(F.cash==cash-2*price0&&Q(id)==qty+2&&running==2&&elapsed==12345);
}
static void rejected101(int id){
 init();choosePurchase101(id);F.cash=P(id)-1;
 int qty=Q(id);u32 cash=F.cash,expense=L.expense;
 action(1);assert(mode==CATALOG&&alert==6&&!delivery);
 assert(F.cash==cash&&Q(id)==qty&&L.expense==expense);
 // A full shed must not redirect to a different shed. Recheck cash on
 // every placement, including the second A after spending the last dollar.
 F.cash=P(id);action(1);placement101(id);
 reachSlot101(4,0);action(1);assert(alert==5&&F.cash==P(id)&&Q(id)==qty);
 reachSlot101(0,0);action(1);assert(!F.cash&&Q(id)==qty+1);
 reachSlot101(0,3);action(1);assert(alert==6&&!F.cash&&!BIN(0)[3]&&Q(id)==qty+1);
 init();N=7;homeField();render();assert(!E.stores);
 choosePurchase101(id);qty=Q(id);cash=F.cash;expense=L.expense;
 action(1);
 if(id<7){placement101(id);action(2);}
 else assert(mode==CATALOG&&alert==5&&!delivery);
 assert(F.cash==cash&&Q(id)==qty&&L.expense==expense);
}
static void manualMove101(void){
 // R cannot dispatch a courier. A still moves an existing supply directly.
 init();action(512);action(32);action(1);assert(mode==MAP&&delivery==7);
 reachSlot101(4,0);int goods=bin54(4,0);
 assert(goods>=22&&goods<=25&&!holdingMove105());action(1);assert(held54&&holdingMove105());
 reachSlot101(0,0);assert(!bin54(0,0));action(256);
 assert(delivery==7&&held54&&!EXTRA.phase&&bin54(4,0)==goods&&!bin54(0,0));
 action(1);assert(!holdingMove105()&&!held54&&!EXTRA.phase&&!bin54(4,0)&&bin54(0,0)==goods);
}
static void outdoor102(int id){
 init();int qty=Q(id),price0=P(id),n=listEntry(-1);
 u32 cash=F.cash,expense=L.expense,ledger=EXTRA.ledger[0][7];
 choosePurchase101(id);action(1);placement101(id);
 // DOS SCEN0. A tractor fits at (62,38), but the next tile is fenced.
 walkTo101(62,38);action(1);placement101(id);
 int first=id<4;
 assert(yardCount102==first&&F.cash==cash-first*price0&&Q(id)==qty+first);
 walkTo101(67,38);action(1);placement101(id);
 int i=SCEN_CARS102+first,ref=YARD_ID102+first;
 assert(yardCount102==first+1&&vehicleHere(67,38,-1)==i);
 assert(id<4||vehicleHere(67,39,-1)==i);
 assert(TYPE(i)==(id==6?7:id)&&machinePrice(ref)==price0);
 action(1);assert(alert==13&&Q(id)==qty+first+1&&F.cash==cash-(first+1)*price0);
 assert(L.expense==expense+(first+1)*price0&&EXTRA.ledger[0][7]==ledger+(first+1)*price0);
 int row=0;while(row<listEntry(-1)&&listEntry(row)!=ref)row++;
 assert(listEntry(-1)==n+first+1&&listEntry(row)==ref&&assetType(ref)==id);
 Rig*u=&JOB54(0).lead;assert(getRig(u,id,67,38)&&u->ref==ref);
 assert(assigned(ref)&&machinePrice(ref)<0&&vehicleHere(67,38,-1)<0);
 returnRig(u,2);assert(carWear102(i)==2&&machinePrice(ref)==price0);
 assert(sellMachine(ref,0)&&Q(id)==qty+first&&vehicleHere(67,38,-1)<0);
 assert(F.cash==cash-first*price0&&yardCount102==first);
}
static void outdoorMove102(void){
 init();running=3;elapsed=12345;int qty=Q(0);
 choosePurchase101(0);action(1);walkTo101(67,38);action(1);
 action(2);action(2);action(2);assert(mode==MAP&&!delivery);
 action(512);action(32);action(1);assert(mode==MAP&&delivery==7);
 walkTo101(67,38);action(1);assert(delivery==300+SCEN_CARS102&&holdingMove105());
 walkTo101(67,40);action(1);assert(!delivery&&!holdingMove105()&&running==3&&elapsed==12345&&machinePrice(YARD_ID102)<0);
 driveOne(SCEN_CARS102);driveOne(SCEN_CARS102);
 assert(vehicleHere(67,40,-1)==SCEN_CARS102&&machinePrice(YARD_ID102)==P(0));
 yard102[0].wear=254;yard102[0].usage=4;
 fleetWeek();assert(!yardCount102&&Q(0)==qty&&vehicleHere(67,40,-1)<0);
}
static void equipmentLimit102(void){
 init();assert(equipmentCount102()==49);
 // Exercise the last free record with both a shed purchase and a yard sale.
 for(int i=0;i<76;i++)yard102[i]=(YardRig102){.car={47,29,0,47,29,{0},0},.item=1};
 yardCount102=F.bought[0]=76;assert(!equipmentFull102());
 choosePurchase101(0);action(1);reachSlot101(0,0);action(1);
 assert(equipmentFull102()&&equipmentCount102()==126);
 u32 cash=F.cash;reachSlot101(0,3);action(1);
 assert(alert==5&&!BIN(0)[3]&&F.cash==cash);
 walkTo101(67,38);action(1);assert(alert==5&&F.cash==cash&&vehicleHere(67,38,-1)<0);
 assert(sellMachine(YARD_ID102+10,0)&&!equipmentFull102());
 action(1);assert(vehicleHere(67,38,-1)==SCEN_CARS102+10&&equipmentFull102()&&F.cash==cash);
 init();N=7;homeField();render();assert(!E.stores&&!equipmentCount102());
 choosePurchase101(0);action(1);walkTo101(67,46);action(1);
 assert(vehicleHere(67,46,-1)==SCEN_CARS102&&equipmentCount102()==1);
}
static void outdoorSave102(void){
 init();for(unsigned j=0;j<sizeof flash84;j++)flash84[j]=255;
 assert(store84(0));
 choosePurchase101(0);action(1);
 walkTo101(66,29);action(1);assert(vehicleHere(66,29,-1)==SCEN_CARS102);
 walkTo101(67,38);action(1);assert(yardCount102==2);
 assert(sellMachine(YARD_ID102,0));
 assert(getRig(&JOB54(0).lead,0,67,38)&&JOB54(0).lead.ref==YARD_ID102+1);
 assert(store84(1));
 init();assert(recall84(1)&&yardCount102==2&&!yard102[0].item&&assigned(YARD_ID102+1));
 assert(recall84(0)&&!yardCount102);
 assert(recall84(1)&&yardCount102==2);returnRig(&JOB54(0).lead,65);
 u8*p=flash84+entries84[1].page*PAGE84;
 p[read32(p+4)-3]=8;write32(p+8,streamHash(p+12,read32(p+4)-12));
 assert(!recall84(1)&&yardCount102==2&&yard102[1].wear==65);
 assert(vehicleHere(67,38,-1)==SCEN_CARS102+1&&assetGrade95(YARD_ID102+1)==1);
 printf("OUTDOOR: all seven types, road, open ground, collision, assignment, drive, wear, shared 126-unit limit, sale and save rollback OK (%d bytes max)\n",PAGE_MAX93);
}
int main(void){
 for(int id=0;id<7;id++)outdoor102(id);
 outdoorMove102();equipmentLimit102();outdoorSave102();
 for(int id=0;id<7;id++)buyTwice101(id);
 for(int id=21;id<41;id++)buyTwice101(id);
 rejected101(0);rejected101(21);rejected101(25);manualMove101();
 puts("BUY: 7 machines, 16 crops, 4 supplies, two placements each, cancellation, funds, storage and direct MOVE OK");
 return 0;
}
