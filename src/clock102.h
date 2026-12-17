// The year belongs to the save. A preset retains the year in its SSM.
// Generated games start in April of the current year (DOS 0x2354).
// A cartridge without a clock has no system date. Keep the release year
// constant so rebuilding the same release always produces the same ROM.
enum { RELEASE_YEAR102=2026 };
typedef struct { unsigned year,seed; } StartClock102;
static int digitPair102(u8 v){
 return (v&15)>9||v>0x99?-1:(v>>4)*10+(v&15);
}
static int validYear102(const u8 *date){
 int y=digitPair102(date[0]),m=digitPair102(date[1]),d=digitPair102(date[2]);
 static const u8 len[]={31,28,31,30,31,30,31,31,30,31,30,31};
 return y>=0&&m>=1&&m<=12&&d>=1&&d<=len[m-1]+(m==2&&!(y&3))&&date[3]<=6?2000+y:0;
}
#ifdef HOSTCHECK
// Inject the independent DOS clock sample used in the price chart fixture.
static u8 rtcDate102[7];
static unsigned clockTicks102=6524;
#else
__attribute__((used)) const char rtcID102[]="SIIRTC_V001";
static void dateRead102(u8 *out){
 // S-3511A date/time read command. No reset or clock-setting commands.
 volatile u16 *port=(volatile u16*)0x080000c4;
 port[2]=1;port[1]=7;port[0]=1;port[0]=5;
 for(int i=7;i>=0;i--){
  int value=4|(((0x65>>i)&1)<<1);
  port[0]=value;port[0]=value;port[0]=value;port[0]=value|1;
 }
 port[1]=5;
 for(int j=0;j<7;j++){
  int b=0;
  for(int i=0;i<8;i++){
   port[0]=4;port[0]=4;port[0]=4;port[0]=5;
   b|=((port[0]>>1)&1)<<i;
  }
  out[j]=b;
 }
 port[0]=1;port[1]=0;port[2]=0;
}
#endif
static StartClock102 startClock102(void){
#ifdef HOSTCHECK
 const u8 *v=rtcDate102; unsigned t=clockTicks102;
#else
 u8 v[7];unsigned t=R(0x108);dateRead102(v);
#endif
 int yr=validYear102(v);
 if(yr)t^=v[4]*3600u+v[5]*60u+v[6];
 t&=65535;
 return (StartClock102){yr?(unsigned)yr:RELEASE_YEAR102,t?t:1};
}
