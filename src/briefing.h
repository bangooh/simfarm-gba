#include "content54.h"
static int portrait;
static void picture(int,int,int);

static const u8 starts54[]={1,6,22,26,34,2};
static const u8 counts54[]={1,16,4,8,9,4};
static const char*const subjects54[]={"FIELD ICONS","CROPS","SPRAYS","MACHINERY","STRUCTURES","LIVESTOCK"};
static const u8 homepics[]={66,22,59,34,42,32};
static const u16 marks72[]={539,631,607,615,611,619,603,623};
static void block72(int x,int y,int w,int h,int id){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)view[(y+j)*32+x+i]=id+j*w+i;
}
static void expertKey(int k,int d,int h){
 if(k&2){if(reading54)reading54=0;else mode=PAUSE;return;}
 if(!reading54){if(d)topic54=(topic54+3)%6;else if(h)topic54=3*(topic54/3)+wrap(topic54%3+h,3);if(k&1){reading54=1;page54=0;}}
 else if(k&1)sound=topic54?FX_ROOSTER:0;
 else page54=wrap(page54+(h?h:d),counts54[topic54]);
}
static void expertView(void){
 clear(0,20);head("FARM EXPERT");
 if(!reading54){
  for(int j=0;j<6;j++){
   int x=2+10*(j%3),y=3+5*(j/3);
   block72(x,y,6,3,680+j*18);
   if(topic54==j)ring78(x*8-1,y*8-1,50,26);
  }
  for(int j=0;j<3;j++)text(1,j+13,help54[0][j]);
  text(1,19,UD LR ":TOPIC B:BACK A:OPEN");return;
 }
 int i=starts54[topic54]+page54;
 if(topic54)block72(12,2,6,3,740);
 if(topic54==1||topic54==5){
  // Original help cards list cow, pig, sheep, horse in this order.
  static const u8 ids[]={32,28,26,30};
  int crop=topic54==1?G(page54):-1;
  clear(0,1);text(1,0,crop>=0?DOS_CROPS_TITLE:DOS_LIVESTOCK_TITLE);
  int end=number(23,0,page54+1);number(text(end,0,"/"),0,counts54[topic54]);
  portrait=crop>=0?crops[crop]:ids[page54];block72(2,5,6,3,680);
  text(10,6,crop>=0?cropName[crop]:help54[i][1]);
  for(int j=0;j<10;j++){
   const char*line=crop>=0?notes[crop][j]:help54[i][j+2];
   if(!line[0])break;
   static const u8 rows[]={8,10,11,13,15};
   text(1,crop<0&&j<5?rows[j]:8+j,line);
  }
 }else if(topic54){
  static const u8 photos[]={52,53,54,55,34,35,36,37,38,39,40,41,42,42,43,43,44,44,51,45,50};
  clear(0,1);text(1,0,subjects54[topic54]);pair(19,0,"NO ",page54+1);
  portrait=photos[i-22];block72(2,5,6,3,680);text(9,6,help54[i][0]);
  for(int j=1;j<=10;j++)text(1,j+7,help54[i][j]);
 }else{
  static const char*const name[]={"CROP",DOS_NUTRIENTS_LOW,DOS_WATER_HIGH,"TOO LITTLE WATER",DOS_TOXICITY_HIGH,"WEEDS","PESTS","DISEASE"};
  clear(0,1);text(1,0,DOS_FIELD_INDEX);
  for(int j=0;j<8;j++){block72(3,2+j*2,2,2,680+j*4);text(7,2+j*2,name[j]);}
 }
 text(1,19,topic54?LR ":PAGE B:TOPICS A:FARMER":"B:TOPICS");
}
static void examine72(void){
 clear(0,20);head("EXAMINE");
 picture(9,2,pic72);
 int i=inspectIndex101;
 if(inspectId72==94){
  text(1,8,label[17+AN(i).sp]);block72(5,10,2,2,740);
  dollars79(15,11,livestockValue(i));
 }else if(inspectId72==92||inspectId72==93){
  int depot=inspectId72==92,w=depot?widths[D(i)[0]-63]:lotSize(i);
  int n=depot?D(i)[3]:w*w;
  text(1,8,label[depot?D(i)[0]-56:7+w]);text(1,10,"DAMAGE:");
  for(int j=0;j<n;j++){
   int x=depot?storageX88(i,j)-D(i)[1]:j%w,y=depot?storageY88(i,j)-D(i)[2]:j/w;
   view[(11+y)*32+1+x]=740+j;
  }
 }else if(inspectId72>=89&&inspectId72<92){
  text(1,8,label[14+inspectId72-89]);text(1,10,"DAMAGE:");
 }else for(int i=0;i<10;i++)text(1,8+i,inspect72[inspectId72][i]);
 text(6,19,"RELEASE A TO CLOSE");
}
static int levels75[5],warning75[5],seasonIndex75,problems75,choices75[8],count75,pressed75;
static int flags75(const Plot*p){
 const u16*f=p->f,*c=param[G(p->crop)];
 int low=(signed char)(c[5]-2*f[13]),high=(signed char)(2*f[14]+c[6]);
 unsigned water=f[6];
 return (low>0&&water<(unsigned)low?8:water>(unsigned)high?2:0)|
  (f[15]<128?128:0)|(f[11]>128?4:0)|(f[8]>52?1:0)|(f[9]>52?16:0)|(f[10]>52?32:0);
}
static void review54(void){
 head("EVALUATION");
 int low=0,toxic=0;
 problems75=0;
 for(int i=0;i<E.fields;i++){
  int bits=flags75(&PLOT54(i));problems75|=bits;
  low+=!!(bits&128);toxic+=!!(bits&4);
 }
 for(int i=0;i<5;i++){
  int v=i<3?EXTRA.scale[i]:(i==3?low:toxic)*80/(E.fields?E.fields:1);
  warning75[i]=i>=3&&v;
  levels75[i]=i>=3&&!v?80:(u16)v>80?80:v;
 }
 seasonIndex75=NOW>=45||NOW<=9?0:NOW<=22?1:NOW<=33?2:3;
 block72(26,3,1,1,744);block72(25,6,4,1,745);
 for(int i=0;i<8;i++)if(problems75&(1<<i))block72(4+2*(i>>1),14+2*(i&1),2,2,680+i*4);
 int hot=0,cold=0,rain=0;
 for(int i=0;i<16;i++){
  int z=(skyIndex()+i)%240,t=tempRows93(CLIM)[z];
  rain+=rainRows93(CLIM)[z];if(t>50)hot+=7*(t-50);if(t<45)cold+=45-t;
 }
 int suggested[16];
 int n=0;
 for(int i=0;i<16;i++){
  const u16*p=param[G(i)];if(p[2]>hot||p[4]/7>cold||p[5]>rain/2)continue;
  suggested[n++]=G(i);
 }
 count75=n>8?8:n;
 for(int j=0;j<count75;j++){
  choices75[j]=suggested[j];
  block72(19+2*(j>>1),14+2*(j&1),2,2,712+j*4);
 }
 text(1,19,auto75?"B:CLOSE  A:OK":"B:WINDOWS  A:CLOSE");
}
