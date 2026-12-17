static void weeklyWind91(int base);
static int skyIndex(void){return L.profile*48+NOW;}
// Eight one-bit feedback shifts at SIMFARM.EXE 0x824d..0x8272.
// Original bits 1..9 provide all eight XORs, from low to high.
static u16 advance89(u16 *seed){
 unsigned x=*seed;
 return *seed=(u16)((x>>8)|(((x>>1)^(x>>2))<<8));
}
static u16 skyWeek(int t,int m,u16 *seed){
 int temp=tempRows93(m)[t],rain=rainy[rainRows93(m)[t]];
 u16 sky=0;
 for(int day=0;day<7;day++){
  int code;
  if(rain&(1<<day))code=temp<=32?4:3;
  else{
   int r=advance89(seed)&7;
   if(temp>85)code=r==2?1:r==5?2:0;
   else if(temp>70)code=r==1||r==7?1:r==2||r==4?2:0;
   else code=r==0||r==4?0:r==1||r==3?2:1;
  }
  sky|=(code>=3?3:code)<<(2*day);
 }
 return sky;
}
static void newSky(Live*l,int m){
 l->sky=skyWeek(l->profile*48+l->now,m,&l->skySeed);
}
// Preview the next week on a local seed, leaving the simulation unchanged.
static int outlookTemp[5];
#define forecastTemp outlookTemp[0]
static u8 outlookIcons[5];
static void forecastStrip(void){
 int idx=skyIndex(),day=L.day+1;
 u16 seed=L.skySeed,sky=L.sky;
 for(int i=0;i<5;i++,day++){
  if(day==7){day=0;idx=(idx+1)%240;sky=skyWeek(idx,CLIM,&seed);}
  int c=(sky>>(2*day))&3;
  outlookTemp[i]=tempRows93(CLIM)[idx];
  outlookIcons[i]=c==3&&tempRows93(CLIM)[idx]<=32?4:c;
 }
}
static int skyDay(int d){return (L.sky>>(2*d))&3;}
static int todayTemp(void){return temperature(NOW)+EXTRA.temp;}
static void dailySky(void){
 EXTRA.temp=smallDraw(5);
 if(!sound){
  if(skyDay(L.day)==3&&todayTemp()>32)sound=FX_THUNDER;
  else if(!L.day)sound=FX_ROOSTER;
  else if(!skyDay(L.day))sound=(L.day&1)?FX_BIRD1:FX_BIRD2;
 }
 static const signed char change[2][4]={{-2,-1,-1,8},{-6,-3,-2,8}};
 if(skyDay(L.day)==3)MORE.rainDays[0]++;
 L.balance+=change[L.wind>=15][skyDay(L.day)];
}
static void weeklySky(void){
 if(L.balance<=-8||L.balance>=8){
  int step=(L.balance>>3)+(L.balance>=8&&EXT.danger[3]?4:0);
  H.landWet=clip(H.landWet+step,12);L.wet=clip(L.wet+step,12);L.balance=0;
 }
 newSky(&L,CLIM);
}
