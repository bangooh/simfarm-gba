// Parcel values use the DOS scenario zone attributes and water reach bit.
static int parcelIndex(int x,int y){return (x>>3)*12+(y>>3);}
static int claimed(int i){return bit(H.land,i);}
static int owner(int i){return claimed(i)?1:JOBS.zone[i]?(JOBS.zone[i]==255?0:2):EXTRA.fresh?0:parcelInfo[N][i][0];}
static int occupiedParcels(void){
 int cnt=0;for(int j=0;j<144;j++)cnt+=!!owner(j);return cnt;
}
static int quoteLand(int i,int occupied0){
 const u8*q=parcelInfo[N][i];return (15000+16*(q[1]+H.landWet)+100*occupied0+500*q[2])&65535;
}
static int assets(void){
 int sum=0,t=occupiedParcels();
 for(int j=0;j<144;j++)if(owner(j)==1)sum+=quoteLand(j,t);
 for(int j=8;j<=16;j++)sum+=F.bought[j]*P(j);
 return sum;
}
static int borrowingRoom(void){
 int max=assets()/3-H.debt;
 return clip(max,9999999-F.cash);
}
static int borrowCash(int amount){
 if(amount<=0||amount>borrowingRoom())return 0;
 int part=(amount+amount*H.rate/100)/20;
 EXTRA.ledger[0][3]+=amount;H.debt+=amount;H.installment+=part?part:1;F.cash+=amount;return 1;
}
static void fundTown(unsigned amount){
 EXT.carry+=amount>>1;EXT.pot+=amount>>2;
}
static int settle(void){
 if(!H.debt||!debit(H.debt))return 0;
 EXTRA.ledger[0][4]+=H.debt;fundTown(H.debt);H.debt=H.installment=H.late=0;return 1;
}
static int canReturn(int);
static void stripLot(int i){
 int a=i/12*8,b=i%12*8;
 for(int j=0;j<96;j++)if(inside(H.feeders[j].x,H.feeders[j].ytype&127,a,b,8,8))H.feeders[j]=(Supply){0};
 for(int x=a;x<a+8;x++)for(int y=b;y<b+8;y++){
  int j=animalAt(x,y);while(j>=0){loseAnimal(j);j=animalAt(x,y);}
  j=vehicleHere(x,y,-1);if(j>=0)sellMachine(carRef102(j),1);
  wreckBuilding(x,y);
  int p=x*96+y;if(kind(p)||switchTile(p)||naturalObstacle(p))scar(p);
 }
 JOBS.zone[i]=255;H.land[i>>3]&=~(1<<(i&7));invalidateNav();flow();
}
static void fenceLot(int i){
 int a=i/12*8,b=i%12*8;
 for(int x=a;x<a+8;x++)for(int y=b;y<b+8;y++){
  int edge0=(x==a&&(!a||owner(i-12)!=1))||(x==a+7&&(a==88||owner(i+12)!=1))||
    (y==b&&(!b||owner(i-1)!=1))||(y==b+7&&(b==88||owner(i+1)!=1));
  int p=x*96+y;
  if(!edge0||kind(p)||occupied(x,y)||vehicleHere(x,y,-1)>=0||animalAt(x,y)>=0||stationAt(x,y)>=0)continue;
  if((unsigned)(baseAt(p)-17)>=16&&!naturalObstacle(p)&&!reclaimed(p))continue;
  if(naturalObstacle(p))scar(p);
  state.works[N][p>>2]|=3<<((p&3)*2);
 }
 invalidateNav();
}
#include "town.h"
#include "economy.h"
static void bankWeek(void){
 develop();
 if(NOW&3)return;
 taxMonth();if(JOBS.loanLost)return;
 // 0xCFA6 calls 05FD:00D0 (file 0x82A0), the same stream as market prices.
 if(!NOW)H.rate=8+(draw()&7);
 if((NOW==0||NOW==8||NOW==24||NOW==36)&&H.debt&&H.installment){
  if(!debit(H.installment)){H.late=4;notice54(38);return;}
  EXTRA.ledger[0][4]+=H.installment;fundTown(H.installment);H.debt=H.debt>H.installment?H.debt-H.installment:0;
  if(!H.debt)H.installment=0;
  H.late=0;
 }
}
static int input72,bankAction,bankHelp101;
static void resetFinance(void){bankDigit72=bankAction=bankHelp101=input72=0;}
enum {BANK_CLEAR=10,BANK_ZERO,BANK_HELP,BANK_REPAY,BANK_OK,BANK_CLOSE};
// BANKTERM has three rows of digits alongside two rows of action buttons.
// Keep the number pad's left wrap so 1 followed by left still reaches 0.
typedef struct {u8 x,y,w,h,left,right,up,down;} BankKey101;
static const BankKey101 bankKeys101[]={
 [7]={40,106,13,10,BANK_CLEAR,8,1,4},
 [8]={53,106,13,10,7,9,2,5},
 [9]={66,106,14,10,8,BANK_CLEAR,3,6},
 [BANK_CLEAR]={80,106,13,10,9,BANK_REPAY,BANK_ZERO,BANK_HELP},
 [4]={40,116,13,10,BANK_HELP,5,7,1},
 [5]={53,116,13,10,4,6,8,2},
 [6]={66,116,14,10,5,BANK_HELP,9,3},
 [BANK_HELP]={80,116,13,10,6,BANK_REPAY,BANK_CLEAR,BANK_ZERO},
 [1]={40,126,13,10,BANK_ZERO,2,4,7},
 [2]={53,126,13,10,1,3,5,8},
 [3]={66,126,14,10,2,BANK_ZERO,6,9},
 [BANK_ZERO]={80,126,13,10,3,BANK_OK,BANK_HELP,BANK_CLEAR},
 [BANK_REPAY]={120,106,73,15,BANK_CLEAR,BANK_REPAY,BANK_REPAY,BANK_OK},
 [BANK_OK]={120,121,33,15,BANK_ZERO,BANK_CLOSE,BANK_REPAY,BANK_OK},
 [BANK_CLOSE]={153,121,40,15,BANK_OK,BANK_CLOSE,BANK_REPAY,BANK_CLOSE}
};
static void banking(int k,int d,int h){
 if(k&2){
  if(bankDigit72)bankDigit72=0;
  else{windowRoot=0;mode=PAUSE;sound=FX_CLICK;}
  return;
 }
 if(!bankDigit72){
  if(d)bankAction^=1;
  if(k&1)bankDigit72=bankAction?BANK_REPAY:1;
  return;
 }
 const BankKey101 *key=bankKeys101+bankDigit72;
 if(d)bankDigit72=d<0?key->up:key->down;
 else if(h&&(k&48))bankDigit72=h<0?key->left:key->right;
 if(!(k&1))return;
 sound=FX_COMPBEEP;
 switch(bankDigit72){
  case BANK_CLOSE:bankDigit72=windowRoot=0;mode=PAUSE;break;
  // DOS 0x47623. REPAY uses the full debt and preserves LOAN AMOUNT.
  case BANK_REPAY:if(H.debt&&!settle())alert=6;break;
  case BANK_OK:if(input72){if(borrowCash(input72))input72=0;else alert=17;}break;
  case BANK_HELP:bankHelp101=1;break;
  case BANK_CLEAR:input72=0;break;
  default:input72=clip(input72*10+(bankDigit72==BANK_ZERO?0:bankDigit72),borrowingRoom());break;
 }
}
static void financeView(void){
 pair(4,3,"RATE ",H.rate);text(11,3,"%");
 const char*names[]={"CASH","CREDIT","DEBT","PAYMENT","BORROW","REPAY ALL"};
 int values[]={F.cash,borrowingRoom(),H.debt,H.installment,input72,H.debt};
 for(int j=0;j<(bankHelp101?4:6);j++){
  int y=4+j;text(5,y,names[j]);dollars79(25,y,values[j]);
  if(!bankDigit72&&j==4+bankAction)line78(4,y,26);
 }
 if(bankHelp101){
  text(4,8,"LOAN   BORROW  REPAY");
  text(4,9,"AMOUNT AMOUNT  LOAN");
  text(4,10,"KEYPAD         IN FULL");
 }else if(alert)text(5,10,alert==6?DOS_FUNDS_LOW:"CHECK CREDIT LIMIT");
 else if(H.late)text(5,10,"MISSED PAYMENT");
 if(bankDigit72){
  const BankKey101 *key=bankKeys101+bankDigit72;
  ring78(key->x,key->y,key->w,key->h);
  text(0,19,"D-PAD:MOVE  B:BACK  A:PRESS");
 }else text(0,19,UD ":SELECT  B:CLOSE  A:KEYPAD");
}
static int canReturn(int i){
 if(owner(i)!=1||i==HOMESITE)return 0;
 for(int x=i/12*8;x<i/12*8+8;x++)for(int y=i%12*8;y<i%12*8+8;y++){

  if(cropAt(x,y)>=0||waterAt(x,y)>=0)return 0;
  int car=vehicleHere(x,y,-1);
  if(car>=0&&machinePrice(carRef102(car))<0)return 0;
  if(depotFor(x,y)>=0)for(int k=0;k<E.fields;k++)if(JOB54(k).kind)return 0;
 }
 return 1;
}
static void tradeParcel101(int i){
 int price0=quoteLand(i,occupiedParcels());
 if(owner(i)){
  if(owner(i)!=1)return;
  if(i==HOMESITE){event72=13;return;}
  if(!canReturn(i)){
   for(int j=0;j<E.fields;j++)if(parcelIndex(FIELD54(j)[0],FIELD54(j)[1])==i){event72=14;return;}
   sound=FX_UHOH;return;
  }
  stripLot(i);EXTRA.ledger[0][2]+=price0;F.cash=clip(F.cash+price0,9999999);L.income+=price0;
 }else{
  if(!debit(price0))return;
  EXTRA.ledger[0][8]+=price0;JOBS.zone[i]=0;mark(H.land,i);fenceLot(i);
 }
 dirty72=routesDirty=1;sound=FX_PLOPITEM;
}
