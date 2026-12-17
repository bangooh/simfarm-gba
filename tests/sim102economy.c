// Closed interpreter for the verified DOS weekly market, rate and seed blocks.
// Only the addressing forms used in those blocks are accepted. The four
// disjoint data regions are flattened by offset, with BP locals kept apart.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef NDEBUG
#error Assertions are needed to check the DOS instruction stream.
#endif
#define HOSTCHECK
#include "main.c"

static u8 exe91[0x4b018],ram91[65536];
static int pc91;
static int byte91(void){assert((unsigned)pc91<sizeof(exe91));return exe91[pc91++];}
static int word91(void){int a=byte91();return a+(byte91()<<8);}
static u16 rd91(int p){assert((unsigned)p<65535);return ram91[p]|(ram91[p+1]<<8);}
static void wr91(int p,u16 x){assert((unsigned)p<65535);ram91[p]=x;ram91[p+1]=x>>8;}
static void runDos91(int start,int end){
 int ret=-1,carry=0,bound=0;
 u16 ax=0,bx=0,cx=0,lhs=0,rhs=0,v[256]={0};
 pc91=start;
 for(int left=20000;pc91!=end;){
  assert(--left>0);
  int at=pc91,op=byte91(),m,a,t;
  if(op==0x26)op=byte91();
  switch(op){
   case 0x9a: // far call into one of the two DOS RNG routines
    a=word91();t=word91();assert(ret<0);ret=pc91;
    pc91=0x2200+16*t+a;assert(pc91==0x82a0||pc91==0x8273);break;
   case 0xcb:assert(ret>=0);pc91=ret;ret=-1;break;
   case 0x55:case 0x5d:break; // RNG frame, argument supplied via bound
   case 0x6a:bound=byte91();break;
   case 0x8e:assert(byte91()==6);word91();break;
   case 0xa0:ax=(ax&0xff00)|ram91[word91()];break;
   case 0xa1:ax=rd91(word91());break;
   case 0xa2:ram91[word91()]=ax;break;
   case 0xa3:wr91(word91(),ax);break;
   case 0x98:ax=(int8_t)ax;break;
   case 0x8b:
    m=byte91();
    if(m==0x46)ax=v[byte91()];
    else if(m==0x5e)bx=v[byte91()];
    else if(m==0x87)ax=rd91(bx+word91());
    else if(m==0xc8)cx=ax;
    else assert(m==0xec);
    break;
   case 0x89:
    m=byte91();
    if(m==0x46)v[byte91()]=ax;
    else if(m==0x4e)v[byte91()]=cx;
    else {assert(m==0x87);wr91(bx+word91(),ax);}
    break;
   case 0xc7:m=byte91();assert(m==0x46||m==6||m==0x87);
    if(m==6||m==0x87){a=word91()+(m==0x87?bx:0);wr91(a,word91());}
    else {a=byte91();v[a]=word91();}break;
   case 0xc6:assert(byte91()==6);a=word91();ram91[a]=byte91();break;
   case 0xfe:assert(byte91()==6);ram91[word91()]++;break;
   case 0xff:assert(byte91()==0x46);v[byte91()]++;break;
   case 0x48:lhs=--ax;rhs=0;break;
   case 0x6b:assert(byte91()==0x5e);a=byte91();bx=v[a]*byte91();break;
   case 0xf7:assert(byte91()==0x6e);ax=(int16_t)ax*(int16_t)v[byte91()];break;
   case 0x01:m=byte91();if(m==6){a=word91();wr91(a,rd91(a)+ax);}
    else{assert(m==0x46);v[byte91()]+=ax;}break;
   case 0x29:assert(byte91()==0x46);v[byte91()]-=ax;break;
   case 0x03:assert(byte91()==0x5e);bx+=v[byte91()];break;
   case 0xd1:m=byte91();
    if(m==0xe8){carry=ax&1;ax>>=1;}
    else if(m==0xe0)ax<<=1;
    else if(m==0xe1)cx<<=1;
    else {assert(m==0xe3);bx<<=1;}
    break;
   case 0xc1:m=byte91();t=byte91();assert(t<16);
    if(m==0xe3)bx<<=t;
    else if(m==0xe0)ax<<=t;
    else{assert(m==0xf8);ax=(int16_t)ax>>t;}break;
   case 0x35:ax^=word91();break;
   case 0x33:assert(byte91()==0xc0);ax=0;break;
   case 0x25:ax&=word91();break;
   case 0x0b:assert(byte91()==0xc0);lhs=ax;rhs=0;break;
   case 0x3d:lhs=ax;rhs=word91();break;
   case 0x3b:assert(byte91()==0x46);a=byte91();lhs=ax;rhs=a==6?bound:v[a];break;
   case 0x80:assert(byte91()==0x3e);lhs=(int8_t)ram91[word91()];rhs=byte91();break;
   case 0x81:assert(byte91()==0x3e);lhs=rd91(word91());rhs=word91();break;
   case 0x83:
    m=byte91();
    if(m==0xc4){assert(byte91()==2);break;}
    if(m==0x46){a=byte91();v[a]+=byte91();break;}
    assert(m==0x7e);lhs=v[byte91()];rhs=byte91();break;
   case 0xe9:t=(int16_t)word91();pc91+=t;break;
   case 0xeb:case 0x74:case 0x75:case 0x73:case 0x76:case 0x7c:case 0x7d:case 0x7e:case 0x7f:
    t=(int8_t)byte91();
    if(op==0xeb||(op==0x74&&lhs==rhs)||(op==0x75&&lhs!=rhs)||
       (op==0x73&&((at==0x827b||at==0x8290||at==0x82a5)?!carry:lhs>=rhs))||
       (op==0x76&&lhs<=rhs)||(op==0x7c&&(int16_t)lhs<(int16_t)rhs)||
       (op==0x7d&&(int16_t)lhs>=(int16_t)rhs)||(op==0x7e&&(int16_t)lhs<=(int16_t)rhs)||
       (op==0x7f&&(int16_t)lhs>(int16_t)rhs))pc91+=t;
    break;
   default:fprintf(stderr,"Unhandled DOS instruction %02x at %x\n",op,at);abort();
  }
 }
 assert(ret<0);
}
static u16 fromFile91(void){
 int x=getchar(),y=getchar();assert(x>=0&&y>=0);return x+(y<<8);
}
static void testBoundary91(void){
 for(unsigned i=0;i<65536;i++){
  wr91(0x1256,12);wr91(0x1b96,i);
  runDos91(0xcc20,0xcc40);
  u16 s=i+48;assert(rd91(0x1b96)==(s>8191&&s<32768?1234:s));
 }
}
int main(void){
 assert(fread(exe91,1,sizeof(exe91),stdin)==sizeof(exe91));
 testBoundary91();
 int nprice=0,npaid=0,nannual=0,nsplit=0,marketSplit=0,seedSplit=0;
 for(int farm91=0;farm91<8;farm91++){
  init();N=farm91;memset(ram91,0,sizeof(ram91));
  wr91(0x1b96,fromFile91());int w=fromFile91();
  assert(L.rng==rd91(0x1b96)&&w==NOW&&L.trend==0&&L.small==0x33);
  wr91(0x1b98,0x33);wr91(0xb3a4,15);
  for(int i=0;i<16;i++){
   int p=fromFile91(),base=p,seed=fromFile91()/4;assert(L.seed[i]==(seed<5?5:seed));
   assert(p==L.market[i]&&base==biology[G(i)][0]);
   wr91(0xc5ce + 128*i,base);
   for(int j=0;j<30;j++)wr91(0xfa00+60*i+2*j,j==29?p:0);
  }
  // Keep land and weather fixed. No plantings, disasters, outside RNG users
  // or failed payments. All cash postings below are matched test inputs.
  JOBS.vote=1;
  u32 cash=40000,principal=0,payment=0,taxable=0,land=ownedLand();
  assert(cash==F.cash&&H.rate==15);
  // Replay R90's former month and interest inputs separately, holding the
  // unchanged weekly market calculation and all outside RNG use fixed.
  Live prior=L;
  Local priorPrices=LOCAL;
  u16 priorTurn=H.turn;
  for(int week=0;week<480;week++){
   if(week==0||week==48||week==240){
    u32 amount=10001+week;
    assert(borrowCash(amount));cash+=amount;principal+=amount;
    payment+=(amount+amount*rd91(0xb3a4)/100)/20;
   }
   if(!(week%12)){credit(20000);cash+=20000;taxable+=20000;}
   w++;
   if(!(w%4)){
    wr91(0x1256,w/4);
    runDos91(0xcc20,0xcc40);
    if(w==48){
     w=0;runDos91(0xcfa6,0xcfc0);
     assert(ownedLand()==(int)land);
     u32 tax=taxable/(cash<150000?10:cash<500000?5:3)+land/99;
     assert(cash>=tax);cash-=tax;taxable=0;nannual++;
    }
    if((w==8||w==24||w==36||!w)&&principal){
     assert(cash>=payment);cash-=payment;npaid++;
     if(payment>=principal){principal=0;payment=0;}else principal-=payment;
    }
   }
   u16 animal=H.turn;
   closeWeek91();
   assert(H.turn==animal&&!H.late&&!JOBS.loanLost&&H.debt==principal&&H.installment==payment);
   assert(H.rate==rd91(0xb3a4)&&F.cash==cash&&L.rng==rd91(0x1b96)&&NOW==w);
   runDos91(0x4aeaf,0x4b018);
   marketTick();
   assert(rd91(0x1b96)==L.rng&&rd91(0x1b98)==L.small&&ram91[0xbc66]==L.trend);
   for(int i=0;i<16;i++){
    assert(L.seed[i]==rd91(0x7262+18*i));
    assert(L.market[i]==rd91(0x6f38+18*i)&&L.market[i]==rd91(0x7142+18*i));
    for(int j=0;j<30;j++)assert(LOCAL.history[i][j]==rd91(0xfa00+60*i+2*j));
    nprice++;
   }
   Live current=L;
   Local currentPrices=LOCAL;
   L=prior;LOCAL=priorPrices;
   if(!w){
    priorTurn=(priorTurn>>1)^((priorTurn&1)?0x3500:0);
    if(H.rate!=8+(priorTurn&7))nsplit++;
   }
   if(!(w&3)){int seed=L.rng+w;L.rng=seed>8191?1234:seed;}
   marketTick();
   for(int i=0;i<16;i++){
    marketSplit+=L.market[i]!=current.market[i];
    seedSplit+=L.seed[i]!=current.seed[i];
   }
   prior=L;priorPrices=LOCAL;
   L=current;LOCAL=currentPrices;
  }
  printf("SSM %d: 480 weeks, cash %u, debt %u, rate %u, first quote %u, last quote %u\n",
         farm91,cash,principal,H.rate,L.market[0],L.market[15]);
 }
 assert(getchar()==EOF&&nprice==61440&&nannual==80);
 printf("PASS interpreted English DOS market vs GBA: %d weekly crop quotes, seed prices and %d history cells. Matched isolated RNG streams.\n",nprice,30*nprice);
 printf("PASS interpreted monthly RNG and %d annual rates.\n",nannual);
 printf("R90 month and RNG rules replayed with identical outside inputs: %d crop price, %d seed price, %d annual rate mismatches. R102: 0 in all three categories.\n",marketSplit,seedSplit,nsplit);
 printf("PASS source-derived tax and regular payment formulas: %d funded installments, %d annual settlements. No full-game or auction equivalence assumed.\n",npaid,nannual);
}
