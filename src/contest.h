// Work.pad bits 0..1 remain the reconstruction flags. Bits 2..3 weeks,
// 4..6 species (4 rodeo, 5 fair without candidate), 7 entry paid.
#define EVENT_WEEKS ((JOBS.pad>>2)&3)
#define EVENT_KIND ((JOBS.pad>>4)&7)
static int contestBox,contestType;
static void contestWeek(void){
 if(EVENT_WEEKS){
  JOBS.pad-=4;
  if(EVENT_WEEKS)return;
  int paid=JOBS.pad&128;
  contestType=EVENT_KIND;JOBS.pad&=3;
  if(!paid||contestType>4)return;
  // 0xDC0C and 0xDC84 both call 0x824D, not the price generator.
  int roll=advance89(&LOCAL.stream);
  int win=contestType==4?(roll&3)==2:roll&1;
  // DOS 0xDC33 and 0xDCD8 call the cash-only path (type 0).
  // L.income is also the tax base. Neither it nor machine sales is a prize.
  if(win)F.cash=clip(F.cash+1000,9999999);
  sound=win?FX_CHEERS:FX_BOOS;contestBox=win?2:3;running=0;
  return;
 }
 if((EXTRA.options&4)||(NOW!=24&&NOW!=36))return;
 int i=0;
 for(;i<144;i++)if(owner(i)==2&&(townByte(i)&15)==4)break;
 if(i==144||(NOW==24&&F.cash<1000))return;
 contestType=NOW==24?4:!H.size||F.cash<200?5:AN(smallDraw(H.size)).sp;
 JOBS.pad=(JOBS.pad&3)|(contestType<<4)|((NOW==24?2:3)<<2);
 contestBox=1;running=0;
}
static void contestKey(int k){
 if(!(k&3))return;
 if((k&3)==1&&contestBox==1&&contestType!=5&&EVENT_WEEKS&&!(JOBS.pad&128)){
  if(!debit(contestType==4?500:200)){sound=FX_UHOH;return;}
  BOOK81.misc+=contestType==4?500:200;
  JOBS.pad|=128;
 }
 contestBox=0;
}
// DOS CA98/CABC/CB6D use portrait 74 for each initial question.
// DCD0 awards the species portrait only on a fair win. DD27 uses 74.
static int contestPhoto103(void){
 if(contestBox==1)return 74;
 if(contestType==4)return contestBox==2?75:76;
 return contestType<4&&contestBox==2?70+contestType:74;
}
static const char events72[][10][28]; // Defined later in briefing.h.
static void contestView(void){
 // DOS data 0x866AA..0x86848 and the four names at 0x869AC.
 static const char *const names103[]={DOS_FAIR_NAME_0,DOS_FAIR_NAME_1,DOS_FAIR_NAME_2,DOS_FAIR_NAME_3};
 if(contestType==4){
  if(contestBox==1){
   for(int j=0;j<7;j++)text(1,8+j,events72[61][j]);
  }else if(contestBox==2){
   text(1,8,DOS_RODEO_WON_1);
   text(1,9,DOS_RODEO_WON_2);
  }else{
   text(1,8,DOS_RODEO_LOST_1);
   text(1,9,DOS_RODEO_LOST_2);
  }
 }else if(contestBox==1){
  text(1,8,DOS_FAIR_TITLE);
  if(contestType<4){
   const char *species=label[17+contestType];
   text(1,9,DOS_FAIR_ENTER);
   int x=text(1,10,names103[contestType]);
   x=text(text(x,10,DOS_FAIR_ARTICLE),10,species);
   text(x,10,DOS_FAIR_IN);
   text(text(1,11,species),11,DOS_FAIR_JUDGE);
   text(1,12,DOS_FAIR_FEE);
  }
 }else if(contestType<4){
  int x=text(1,8,names103[contestType]);
  if(contestBox==2){
   text(x,8,DOS_FAIR_WON_1);
   text(1,9,DOS_FAIR_WON_2);
  }else{
   text(x,8,DOS_FAIR_LOST_1);
   text(1,9,DOS_FAIR_LOST_2);
  }
 }
 text(2,19,contestBox==1&&contestType!=5?"B:CANCEL    A:OK":"B:CLOSE     A:OK");
}
