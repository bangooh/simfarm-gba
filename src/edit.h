static const char *const editNames[]={"MOVE","VIEW","PAVED ROAD","DIRT ROAD","FENCE","GATE","DITCH","VALVE","HAY","TROUGH","TREES","BULLDOZE","PLANT","SPRAY","HELP"};
enum {FORECAST=15,FORECAST_POPUP};
static int forecastColumn;
static int inForecast(void){return mode==EDITBAR&&editPick==FORECAST;}
static int inWeatherPopup(void){return mode==EDITBAR&&editPick==FORECAST_POPUP;}
static const char *skyLabel(int i){
 static const char *const names[]={"CLEAR","PART CLOUDY","CLOUDY","RAIN","SNOW"};
 return names[outlookIcons[i]];
}
static void editKey(int k,int d,int h){
 if(inWeatherPopup()){
  if(k&2)editPick=FORECAST;
  return;
 }
 if(k&8){desktop();win=7;return;}
 if(k&512)return;
 if(inForecast()){
  if(k&2||d>0)editPick=forecastColumn;
  else if(d<0)editPick=14;
  else if(k&1)editPick=FORECAST_POPUP;
  return;
 }
 if(k&2){mode=MAP;return;}
 if(d<0&&editPick<2){forecastColumn=editPick;editPick=FORECAST;return;}
 if(d>0&&editPick==14){forecastColumn=0;editPick=FORECAST;return;}
 if(d)editPick=editPick<12?(editPick>=10&&d>0?12:editPick+2*d):editPick==12&&d<0?10:editPick+d;
 if(h&&editPick<12)editPick^=1;
 if(!(k&1))return;
 static const u8 tools[]={0,0,2,1,3,0,4,0,0,0,5,0,0,0,0};
 if(editPick==12||editPick==13){mode=CHOICE;popupPick=0;return;}
 if(editPick==14){toolHelp99=1;return;}
 // Choosing a tool is not a change to the simulation speed or day timer.
 if(editPick==5||editPick==7){engineering=editPick;mode=MAP;return;}
 if(editPick==0){held54=0;delivery=7;mode=MAP;return;}
 if(editPick==8||editPick==9){delivery=editPick-3;mode=MAP;return;}
 if(editPick==11){project=7;blueprint=1;armed=0;}
 else if(tools[editPick]){tool=tools[editPick];drag=0;}
 else if(editPick!=1){alert=17;return;}
 mode=MAP;
}
static void chooseFromMap(int k,int d,int h){
 if(k&2){mode=EDITBAR;return;}
 if(editPick==12){
  int column=popupPick&8;
  if((k&48)&&h)column=h>0?8:0;
  popupPick=column+wrap((popupPick&7)+d,8);
 }else popupPick=wrap(popupPick+d,4);
 if(k&1){
  mode=MAP;
  if(editPick==12){seedSlot=popupPick;project=armed=0;blueprint=1;}
  else target=1;
 }
}
// DOS places the two columns in crop slot order, with the spray list
// immediately beside the same toolbar. Both leave the date row untouched.
enum {POP_FROM101=4, POP_INK101=971, POP_CANS101=983};
static int popupTop101(void){return editPick==12?8:12;}
static int popupEnd101(void){return editPick==12?30:16;}
static int popupCovers101(int x,int y){
 return mode==CHOICE&&x>=POP_FROM101&&x<popupEnd101()&&y>=popupTop101()&&y<17;
}
static const char*popupName101(int i){
 return editPick==12?item(25+i):i?item(21+i):"FERTILIZE";
}
static int popupLetter101(int c){return c>='A'&&c<='Z'?c-'A'+1:0;}
#ifndef HOSTCHECK
// CHOICE needs no digits or frame art. Reuse that part of the panel bank
// for the DOS white-on-red selection and the four stockroom supply icons.
static void popupArt101(const u8 supplies[][64]){
 volatile u16 *dst=(volatile u16*)(0x6000000+64*POP_INK101);
 const char *name=popupName101(popupPick);
 for(int j=0;j<(editPick==12?12:11);j++){
  const u8 *src=panelTiles[popupLetter101(*name)];
  if(*name)name++;
  for(int p=0;p<64;p+=2)
   *dst++=(src[p]==panelTiles[0][0]?4:15)|((src[p+1]==panelTiles[0][0]?4:15)<<8);
 }
 if(editPick==13){
  dst=(volatile u16*)(0x6000000+64*POP_CANS101);
  for(int i=7;i<=10;i++)for(int p=0;p<64;p+=2)
   *dst++=supplies[i][p]|(supplies[i][p+1]<<8);
 }
}
#endif
static void popupView(void){
 int seeds=editPick==12,top=popupTop101();
 const char*title=seeds?"PLANT FIELD":"SPRAY FIELD";
 for(int x=POP_FROM101;x<popupEnd101();x++){
  view[top*32+x]=944+(x==POP_FROM101?0:popupLetter101(*title));
  if(x!=POP_FROM101&&*title)title++;
 }
 for(int i=0;i<(seeds?16:4);i++){
  u16 *cell=view+(top+1+(i&7))*32+POP_FROM101+13*(i/8);
  const char *name=popupName101(i);
  *cell++=seeds?832+i:POP_CANS101+i;
  for(int j=0;j<(seeds?12:11);j++){
   *cell++=i==popupPick?POP_INK101+j:944+popupLetter101(*name);
   if(*name)name++;
  }
 }
}
static void forecastRows(void){
 // Extend only the right side of the HUD. All tool buttons remain visible.
 panel(4,1,26,7);
 for(int x=4;x<30;x++){
  view[32+x]=984+(x==4?0:x==29?2:1);
  view[7*32+x]=989+(x==4?0:x==29?2:1);
 }
 for(int y=2;y<=6;y++){view[32*y+4]=987;view[32*y+29]=988;}
 for(int i=0;i<3;i++){
  int y=2+2*i;
  pair(7,y,"D",1+(L.day+1+i)%7);
  text(11,y,skyLabel(i));
  pair(24,y,"F ",outlookTemp[i]);
 }
}
static void weatherPopup(void){
 int day=(L.day+1)%7,idx=(skyIndex()+1)%240;
 panel(5,3,24,13);
 text(7,4,"TOMORROW");pair(21,4,"DAY ",day+1);
 text(16,6,skyLabel(0));pair(16,8,"TEMP F ",forecastTemp);
 pair(16,10,"WIND ",L.wind);pair(16,11,"WETNESS ",L.wet);
 pair(6,13,"NEXT F ",tempRows93(CLIM)[idx]);pair(17,13,"WET DAYS ",rainRows93(CLIM)[idx]);
 text(7,14,"B:BACK");
 for(int y=3;y<=15;y++)for(int x=5;x<=28;x++){
  u16 *v=view+32*y+x;
  if(y==3||y==15)*v=984+(y==3?0:5)+(x==5?0:x==28?2:1);
  else if(x==5||x==28)*v=x==5?987:988;
  else if(y!=4&&y!=14){
   int c=*v-848;
   *v=944+(c>='A'&&c<='Z'?c-'A'+1:c>='0'&&c<='9'?c-'0'+27:0);
  }
 }
}
// Keep all 17 visible rows contiguous, even with AUTO SCROLL off.
// Menus keep their fixed coordinates. The atlas previews the same footprint.
static int fieldTop105(void){
 int y=ty-Y;
 return y==0?0:y>=18?3:1;
}
static int editTop105(void){return mode==MAP?fieldTop105():1;}
static void playHUD(void){
 static const char *const month[]={"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
 int top=editTop105(),sky=top?0:17,status=top==3?1:18;
 clear(sky,1);clear(status,2);
 forecastStrip();
 if(inForecast()){
  text(5,sky,"FORECAST");text(15,sky,"B:BACK A:OPEN");
 }else if(mode==CHOICE){
  text(5,sky,editNames[editPick]);text(19,sky,"B:BACK A:OK");
 }else if(alert==2&&redError)number(text(1,sky,"SAVE ERROR "),sky,redError);
 else if(alert)text(1,sky,msg[alert]);
 else if(mode==MAP&&!target&&hitDepot()>=0)text(5,sky,"A:EXAMINE");
 else if(target){text(0,sky,label[21+popupPick]);text(15,sky,"B:BACK A:FIELD");}
 else{
  text(4,sky,"FORECAST");text(13,sky,skyLabel(0));pair(25,sky,"F ",forecastTemp);
 }
 // Week and month follow the DOS date. Reserve the full cash value,
 // shortening the date label for unusually large balances.
 int cash=start79(30,F.cash)-1;
 int x=0;
 if(cash>=23)x=text(x,status,"DATE ");
 x=number(text(x,status,"W"),status,1+(NOW&3));
 x=text(x+1,status,month[NOW/4]);
 number(x+1,status,year[N]+L.years);
 text(cash-6,status,"FUNDS");dollars79(30,status,F.cash);
 if(mode==EDITBAR)text(0,status+1,inWeatherPopup()?"B:BACK":inForecast()?"B:BACK A:OPEN":"D-PAD:TOOL B:BACK A:SELECT");
 else if(mode==CHOICE)text(0,status+1,editPick==12?"D-PAD:SELECT  B:BACK  A:OK":UD ":SELECT    B:BACK    A:OK");
 else if(target)text(0,status+1,"D-PAD:MOVE B:BACK A:FIELD");
 else{
  text(0,status+1,"B:EDIT");text(9,status+1,"R:");text(11,status+1,ratesText[running]);text(20,status+1,"START:MENU");
 }
}
