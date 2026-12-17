// DOS SELL uses the two high damage bits for both the stamp and price.
static int machineGrade95(u8 wear){return wear>>6;}
static int saleValue(int type,int wear){return P(type)>>machineGrade95(wear);}
static int purchasedMachine87(int k){
 if((unsigned)k>=(unsigned)E.stores*12||LOST(k/12))return 0;
 int span=MATE(k),j=k%12,id=BIN(k/12)[j];
 return span&&j+span<=D(k/12)[3]&&(unsigned)(id-1)<7&&BIN(k/12)[j+span-1]==id;
}
static int machinePrice(int id){
 if(isYard102(id)){
  int k=id-YARD_ID102;YardRig102*r=yard102+k;
  if(k>=yardCount102||!r->item||assigned(id)||r->car.x!=r->car.toX||r->car.y!=r->car.toY)return -1;
  return saleValue(r->item-1,r->wear);
 }
 if(id<=0||id>=LEASE_ID||assigned(id))return -1;
 if(id<=212){
  int i=id-1;if(i<fleetOffset[N]||i>=fleetOffset[N+1]||retired(i))return -1;
  const u8*r=fleetData[i];
  if(r[6]){Vehicle*v=&CAR(r[6]-1);if(v->x!=v->toX||v->y!=v->toY)return -1;}
  return saleValue(r[0]==7?6:r[0],state.wear[i]);
 }
 int k=id-213;
 if(!purchasedMachine87(k))return -1;
 return saleValue(BIN(k/12)[k%12]-1,WEAR(k));
}
static int sellMachine(int id,int destroy){
 int price0=machinePrice(id);if(price0<0)return 0;
 if(isYard102(id))clearYard102(id-YARD_ID102);
 else if(id<=212){
  int i=id-1;u32 cash=F.cash,income=L.income,sold=L.sold;
  u32 oldSales=BOOK81.machines;state.wear[i]=255;retireMachine(i);BOOK81.machines=oldSales;F.cash=cash;L.income=income;L.sold=sold;
 }else{
  int k=id-213;u8*b=BIN(k/12)+k%12;
  L.consumed[*b-1]++;b[MATE(k)-1]=0;*b=0;
  WEAR(k)=USAGE(k)=MATE(k)=0;
 }
 if(!destroy)machineSale81(price0);return 1;
}

static int ownedLand(void){
 int sum=0,t=occupiedParcels();for(int i=0;i<144;i++)if(owner(i)==1)sum+=quoteLand(i,t);
 return sum;
}
static int taxes(void){
 int r=F.cash<150000?10:F.cash<500000?5:3;
 return clip((L.income-JOBS.income0)/r+JOBS.due+ownedLand()/99,9999999);
}
static void notice54(int id){if(!(EXTRA.options&4))EXTRA.notice=id;}
static int auction(int amount){
 for(int i=0;i<E.capacity;i++)if(LOT54(i)){
  EXTRA.ledger[0][1]+=lotPrice(i);credit(lotPrice(i));LOT54(i)=0;QUALITY54(i)=0;if(debit(amount))return 1;
 }
 while(H.size){EXTRA.ledger[0][11]+=livestockValue(H.size-1);credit(livestockValue(H.size-1));H.size--;if(debit(amount))return 1;}
 for(int i=fleetOffset[N];i<fleetOffset[N+1];i++)if(sellMachine(i+1,0)&&debit(amount))return 1;
 for(int k=0;k<MACHINE_CAP;k++)if(sellMachine(k+213,0)&&debit(amount))return 1;
 for(int k=0;k<yardCount102;k++)if(sellMachine(YARD_ID102+k,0)&&debit(amount))return 1;
 for(int i=0;i<144;i++)if(canReturn(i)){

  int price0=quoteLand(i,occupiedParcels());stripLot(i);
  EXTRA.ledger[0][2]+=price0;F.cash=clip(F.cash+price0,9999999);L.income+=price0;JOBS.income0+=price0;if(debit(amount))return 1;
 }
 JOBS.loanLost=1;running=0;return 0;
}
// DOS counts the crop duster with the rest of the equipment. A locked
// crop price is a settlement term, not an asset at face value. SCEN0
// shows Futures 0 both when signed and as the market moves. collect()
// records realized gains or losses separately at harvest.
typedef struct {int land,machinery,herd;} FarmAssets105;
static FarmAssets105 farmAssets105(void){
 FarmAssets105 a={ownedLand(),aircraftCount102()*P(7),0};
 for(int i=0;i<7;i++)a.machinery+=Q(i)*P(i);
 for(int i=0;i<H.size;i++)a.herd+=livestockValue(i);
 return a;
}
static int propertyValue105(FarmAssets105 a){return a.land+a.machinery+a.herd;}
static int tier54(void){
 static const int bound[]={4000,15000,50000,100000,200000,300000,500000};
 int worth=propertyValue105(farmAssets105()),n=0;
 worth=worth/3-(int)H.debt;while(n<7&&worth>=bound[n])n++;return n;
}
static void evaluation54(int annual){
 int totals[3]={0,0,tier54()};
 for(int i=0;i<144;i++){int a=owner(i);if(a)totals[a-1]++;}
 for(int i=0;i<3;i++){
  int delta=annual?totals[i]-EXTRA.delta[i]:0;
  int old=i==2?1:EXTRA.current[i];
  int v=delta*(i==2?12:80)/(old?old:1);
  EXTRA.scale[i]=(u16)v>80?80:v;EXTRA.delta[i]=delta;
  if(i<2){EXTRA.before[i]=old;EXTRA.current[i]=totals[i];}
 }
 EXTRA.initialized=1;
}
// Simulation::month processing leaves principal unchanged on a late payment.
static void taxMonth(void){
 if(H.late){
  if(debit(H.installment)){H.late=0;notice54(42);EXTRA.ledger[0][4]+=H.installment;}
  else if(!--H.late){if(!auction(H.installment)){notice54(39);return;}EXTRA.ledger[0][4]+=H.installment;notice54(40);}
  else notice54(41);
 }
 if(JOBS.grace){
  if(debit(JOBS.due)){EXTRA.ledger[0][10]+=JOBS.due;JOBS.due=0;JOBS.grace=0;notice54(35);}
  else if(!--JOBS.grace){if(auction(JOBS.due)){EXTRA.ledger[0][10]+=JOBS.due;JOBS.due=0;notice54(37);}else notice54(36);}
  else notice54(34);
 }
 if(NOW||JOBS.loanLost)return;
 evaluation54(1);due75[N]=1;int tax=taxes();JOBS.tax=tax;
 JOBS.lastRevenue=L.income-JOBS.income0;JOBS.lastExpense=L.expense-JOBS.expense0;
 if(debit(tax)){EXTRA.ledger[0][10]+=tax;
  JOBS.due=JOBS.grace=0;EXT.pot+=tax;
  annualTown(tax);
 }else{
  JOBS.due=clip(JOBS.due+(JOBS.due>>2)+tax+(tax>>2),9999999);
  EXT.pot=-tax;JOBS.grace=3;notice54(31);
 }
 JOBS.income0=L.income;JOBS.expense0=L.expense;
}
