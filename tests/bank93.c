// After generating the ROM headers, run clang -O0 -fsanitize=undefined bank93.c -o /tmp/bank93 && /tmp/bank93
#define HOSTCHECK
#include "main.c"
#include <assert.h>
#include <stdio.h>

static void testBankWindow93(int id){
 init();N=0;mode=windowRoot=id;
 resetFinance();cursor=0;
}

static void bankRing101(int key,int x,int y,int w,int h){
 assert(mode==BANK&&sheet==BG74_TERMINAL&&bankDigit72==key);
 assert(nr78==1&&rings78[0].x==x&&rings78[0].y==y&&rings78[0].w==w&&rings78[0].h==h);
}
static void keypad101(void){
 testBankWindow93(BANK);render();bankRing101(0,34,63,172,9);
 action(4);action(32);action(16);action(512);action(256);
 assert(!input72&&!bankDigit72&&!H.debt);
 action(1);bankRing101(1,40,126,13,10);
 for(int row0=0;row0<3;row0++){
  for(int col=0;col<3;col++){
   int digit=1+3*row0+col;
   bankRing101(digit,40+13*col,126-10*row0,col==2?14:13,10);
   action(1);assert(input72==digit&&sound==FX_COMPBEEP);
   if(col<2)action(16);
   input72=0;
  }
  if(row0<2){action(32);action(32);action(64);}
 }
 for(int i=0;i<5;i++)action(1);
 assert(input72==99999);action(1);action(1);assert(input72==214921);
 action(16);bankRing101(BANK_CLEAR,80,106,13,10);
 action(1);assert(!input72&&sound==FX_COMPBEEP);
 action(128);action(128);bankRing101(BANK_ZERO,80,126,13,10);
 action(32);action(1);action(16);action(1);assert(input72==30);
 action(64);bankRing101(BANK_HELP,80,116,13,10);
 action(1);assert(bankHelp101&&view[8*32+4]==568+'L'&&sound==FX_COMPBEEP);
 assert(!examineKeys96(17,16)&&bankHelp101);
 assert(!examineKeys96(2,2)&&!bankHelp101&&view[8*32+5]==568+'B');
 assert(input72==30&&!H.debt);
 action(16);bankRing101(BANK_REPAY,120,106,73,15);
 action(1);assert(input72==30&&!H.debt&&F.cash==40000);
 action(128);bankRing101(BANK_OK,120,121,33,15);
 action(16);bankRing101(BANK_CLOSE,153,121,40,15);
 action(1);assert(mode==PAUSE&&!windowRoot&&!bankDigit72&&!H.debt&&F.cash==40000);
 puts("BANK: all 15 keys, single focus, credit cap, clear, held help and close OK");
}
static void bank93(void){
 // DOS SCEN0.SSM. A $1,000 loan is repaid in full even with $100 typed.
 testBankWindow93(BANK);
 assert(!input72&&F.cash==40000&&H.rate==15&&borrowingRoom()==214921);
 action(1);action(1);action(32);action(1);action(1);action(1);
 assert(input72==1000&&!H.debt&&F.cash==40000);
 action(16);action(1);bankRing101(BANK_OK,120,121,33,15);
 assert(sound==FX_COMPBEEP&&!input72&&H.debt==1000&&H.installment==57&&F.cash==41000&&borrowingRoom()==213921);
 action(1);assert(!input72&&H.debt==1000&&F.cash==41000);
 action(2);action(1);action(1);action(32);action(1);action(1);action(2);
 assert(input72==100&&!bankDigit72);
 action(128);assert(bankAction);bankRing101(0,34,71,172,9);
 action(1);bankRing101(BANK_REPAY,120,106,73,15);
 assert(input72==100&&H.debt==1000);
 action(2);assert(bankAction&&!bankDigit72&&H.debt==1000&&F.cash==41000);
 action(1);action(1);assert(sound==FX_COMPBEEP&&bankDigit72==BANK_REPAY);
 assert(input72==100&&!H.debt&&!H.installment&&F.cash==40000&&borrowingRoom()==214921);
 assert(EXTRA.ledger[0][3]==1000&&EXTRA.ledger[0][4]==1000);
 assert(report81().cost[7]==1000&&!report81().spent);
 action(1);assert(F.cash==40000);
 action(2);action(2);assert(mode==PAUSE&&!windowRoot);
 testBankWindow93(BANK);
 assert(borrowCash(1000));F.cash=999;action(128);action(1);action(1);
 assert(alert==6&&H.debt==1000&&H.installment==57&&F.cash==999&&!EXTRA.ledger[0][4]);
 F.cash=1000;action(1);assert(!H.debt&&!H.installment&&!F.cash);
 testBankWindow93(BANK);
 assert(borrowCash(1000));NOW=8;bankWeek();
 assert(H.debt==943&&H.installment==57&&F.cash==40943&&EXTRA.ledger[0][4]==57);
 assert(settle()&&F.cash==40000&&!H.debt&&!H.installment&&EXTRA.ledger[0][4]==1000);
 puts("BANK: DOS scenario 1, full payoff, amount preserved, insufficient funds, quarterly debit OK");
}

static void saleRing97(int right){
 assert(mode==SILOS&&sheet==BG74_SELL&&saleFocus97==right);
 assert(nr78==1&&rings78[0].x==(right?38:10));
 assert(rings78[0].y==(right?63+24*(cursor>2?2:cursor):sellHerd?57:assetList?34:11));
}
static void emptySale97(void){
 saleRing97(0);assert(!cursor);
 const char *msg="NOTHING FOR SALE";
 for(int i=0;msg[i];i++)if(msg[i]!=' ')assert(view[11*32+8+i]==568+msg[i]);
}
static void saleItem101(const char *s){
 // Only the selected name belongs beside the photo. Check that the old
 // AGE, HP, coordinates and duplicate price rows have not reappeared.
 for(int y=2;y<=6;y++)if(y!=4)for(int x=5;x<16;x++)
  assert(view[y*32+x]==(y-1)*30+x);
 int len=0;while(s[len])len++;
 for(int j=0;s[j];j++)if(s[j]!=' ')assert(view[17*32+(30-len)/2+j]==568+s[j]);
}
static void sell93(void){
 testBankWindow93(SILOS);render();
 assert(!assetList&&!sellHerd&&E.capacity==25&&saleBin93(0)<0);
 emptySale97();action(4);action(1);action(16);emptySale97();
 assert(!assetList&&!sellHerd&&F.cash==40000);
 action(128);assert(assetList&&!sellHerd&&listEntry(-1)==49);saleRing97(0);
 for(int i=0;i<49;i++)assert(listEntry(i)&&assetType(listEntry(i))<8);
 assert(!listEntry(49));
 action(16);saleRing97(1);saleItem101("ITEM: 1 OF 49");
 action(64);saleRing97(1);assert(cursor==48);
 action(128);saleRing97(1);assert(!cursor);
 action(32);saleRing97(0);
 action(128);assert(!assetList&&sellHerd&&H.size==4&&livestockValue(0)==928);
 saleRing97(0);action(1);saleRing97(1);assert(F.cash==40000);
 saleItem101("ITEM: 1 OF 4");
 action(32);saleRing97(0);assert(liveClock93()&&H.size==4);
 action(1);saleRing97(1);assert(H.size==4);
 // Original SCEN0: one SELL press sells the selected horse for $928.
 action(1);saleItem101("ITEM: 1 OF 3");
 assert(H.size==3&&F.cash==40928&&EXTRA.ledger[0][11]==928);
 saleRing97(1);action(32);saleRing97(0);
 action(64);assert(assetList&&!sellHerd);action(1);saleRing97(1);
 int first=listEntry(0),price0=quoteAsset(first);
 assert(price0==400);action(1);saleItem101("ITEM: 1 OF 48");
 assert(F.cash==40928u+(u32)price0&&retired(first-1)&&!listEntry(48));
 assert(!EXTRA.ledger[0][1]);
 action(2);assert(mode==PAUSE&&!windowRoot);
 testBankWindow93(SILOS);
 int slotA=2,slotB=7;
 LOT54(slotA)=1;LOT54(slotB)=2;QUALITY54(slotA)=100;QUALITY54(slotB)=200;
 assert(saleBin93(0)==2&&saleBin93(1)==7&&saleBin93(2)<0&&saleBin93(-1)==2);
 int total=lotPrice(2)+lotPrice(7);
 action(1);saleRing97(1);
 action(128);saleItem101("ITEM: 2 OF 2");
 action(1);assert(!cursor&&!LOT54(slotB)&&LOT54(slotA)==1);
 action(1);assert(!LOT54(slotA)&&saleBin93(0)<0);
 emptySale97();assert(F.cash==40000u+(u32)total&&EXTRA.ledger[0][1]==(u32)total);
 // Mid-day inventory changes also return an empty list to the type column.
 LOT54(slotA)=1;action(16);saleRing97(1);
 LOT54(slotA)=0;refreshSale97();render();emptySale97();
 action(2);assert(mode==PAUSE&&!windowRoot);
 // This scenario has empty silos and no machinery, animals or crops.
 testBankWindow93(SILOS);N=1;
 assert(!H.size&&E.capacity==16&&saleBin93(0)<0&&!listEntry(0));
 int collateral=assets();
 for(int j=0;j<6;j++){
  action(j<3?128:64);action(1);action(16);emptySale97();
  assert(F.cash==40000&&assets()==collateral);
  for(int i=0;i<E.capacity;i++)assert(!BROKEN54(i));
 }
 puts("SELL: type to list, one-press sale, item count, empty states, depletion, single focus and ledger OK");
}

static void checkRow95(int row,int number0,int grade,int price0){
 render();
 int y=(8+3*row)*32;
 int end=number0>99?8:7;
 do{assert(view[y+--end]==SELL_TOP95+16+number0%10);number0/=10;}while(number0);
 for(int i=0;i<4;i++)assert(view[y+20+(i&1)+(i/2)*32]==SELL_STAMP95+4*grade+i);
 end=price0>=100000?29:28;
 do{
  end--;
  assert(view[y+end]==SELL_TOP95+16+price0%10);
  assert(view[y+32+end]==SELL_BOTTOM95+16+price0%10);
  price0/=10;
 }while(price0);
 assert(view[y+end-1]==SELL_TOP95+4);
}
static void saleGrades95(void){
 testBankWindow93(SILOS);
 action(256);assert(assetList);action(1);saleRing97(1);
 int id=listEntry(0);assert(id==1&&quoteAsset(id)==400);
 for(int k=0;k<256;k++){
  int grade=k/64;
  state.wear[id-1]=k;WEAR(0)=k;JOBS.damage=k;EXTRA.damage=k;
  assert(assetGrade95(213)==grade&&assetGrade95(598)==grade&&assetGrade95(599)==grade);
  assert(quoteAsset(598)==(6000>>grade)&&quoteAsset(599)==(6000>>grade));
  assert(quoteAsset(id)==(400>>grade));
  checkRow95(0,1,grade,400>>grade);
 }
 state.wear[0]=64;action(1);assert(F.cash==40200);
 action(32);action(256);assert(sellHerd);action(1);saleRing97(1);
 for(int k=0;k<256;k++){
  AN(0).health=k;
  int grade=3-k/64;
  checkRow95(0,1,grade,928>>grade);
 }
 AN(3).health=127;
 action(128);action(128);action(128);checkRow95(2,4,2,232);
 action(1);assert(F.cash==40432&&H.size==3&&cursor==2);
 saleItem101("ITEM: 3 OF 3");
 testBankWindow93(SILOS);
 LOT54(2)=1;
 for(int i=0;i<4;i++)for(int j=0;j<2;j++){
  QUALITY54(2)=i*16384+j*16383;
  checkRow95(0,1,i,lotPrice(2));
 }
 QUALITY54(2)=51001;checkRow95(0,1,3,0);
 clear(0,20);saleRow95(0,0,"STRAWBERRIES",1,65535);
 assert(view[8*32+19]==SELL_TOP95+'S'-32&&view[8*32+20]==SELL_STAMP95+4);
 clear(0,20);saleRow95(0,100,"CROP DUSTER",3,6000);
 assert(view[8*32+19]==SELL_TOP95+'R'-32&&view[8*32+20]==SELL_STAMP95+12);
 puts("SELL grades: 256 wear and health values, 8 crop boundaries, price digits, scrolling and cash OK");
}
int main(void){keypad101();bank93();sell93();saleGrades95();return 0;}
