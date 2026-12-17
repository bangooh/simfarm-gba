static int lossDismiss,topic54,page54,reading54;
#include "world54.h"
#include "help90.h"
#include "loadcrop90.h"
static int saveQuit100,quitChoice100,editClosed102;
static int resetAsk,quitAsk90,title90,bootLoad93;
static int tab,drop,win,editPick,buyTab,buyChoice,art;
static const char *const titles[]={"BUY","SELL","EVALUATION","MAP","WEATHER","BALANCE SHEET","BANK","EDIT","MARKET VALUE","FARM EXPERT"};
enum {ABOUT93, NEW93, SAVE93, SAVEAS93, LOAD93, CROP93, QUIT93};
static const u8 lengths93[]={7,8,5,10,7};
static const char *const choices[5][8]={
 {"ABOUT SIMFARM","NEW GAME","SAVE","SAVE AS","LOAD GAME","LOAD CROP","QUIT"},
 {"MUSIC","SOUND EFFECTS","AUTO BUY","AUTO SCROLL","AUTO DOZE","AUTO GOTO","MESSAGES","AUTO LEASE"},
 {"ULTRA","FAST","NORMAL","SLOW","PAUSE"},{0},
 {"TORNADO","LOCUSTS","DROUGHT","FLOOD","FROST","WINDSTORM","DISABLE"}};
static const int tabsX[]={0,5,13,19,23};
static const u8 optionBits93[]={0,16,0,8,1,2,4,0};
static int on93(int i){
 if(!i)return !!song;
 if(i==2)return L.buy;
 if(i==7)return L.lease;
 return !!((EXTRA.options^30)&optionBits93[i]);
}
static void desktop(void){
 quitAsk90=resetAsk=win=tab=drop=pauseRow=windowRoot=pauseOrigin=0;mode=PAUSE;
}
static void pauseView(void){
 clear(0,6);clear(18,2);
 if(quitAsk90||resetAsk){
  if(quitAsk90){
   panel(2,6,26,7);
   text(4,7,"SAVE BEFORE QUITTING?");
   text(5,9,"YES    CANCEL    NO");
   static const u8 x[]={4,11,21};
   line78(x[quitChoice100],9,x[quitChoice100]+(quitChoice100==1?8:5));
   text(4,12,LR ":PICK B:CANCEL A:OK");return;
  }
  panel(2,6,26,7);text(4,7,DOS_NEW_GAME);
  text(4,9,"TO SAVE, CANCEL AND");text(4,10,"CHOOSE FILE SAVE.");
  text(4,12,"B:CANCEL A:OK");return;
 }
 text(0,0,"FILE");text(5,0,"OPTIONS");text(13,0,"SPEED");text(19,0,"WIN");text(23,0,"DISAST.");
 if(tab){int x=tabsX[tab-1]*8;ring78(x,0,(tab==5?240:tabsX[tab]*8)-x,10);}else ring78(7+win*25,11,26,26);
 if(!tab)text(1,5,titles[win]);
 else if(!drop){
  text(1,5,tab==4?"WINDOWS":tab==5?"DISASTERS":"");
  text(15,5,DOWN ":ICONS");
 }else{
  int t=tab-1,x=t==0?0:t==1?4:t==2?10:12;
  int len=lengths93[t],end74=6+len;
  panel(x,5,30-x,end74-4);
  for(int k=x;k<=29;k++){
   view[32*5+k]=984+(k==x?0:k==29?2:1);
   view[32*end74+k]=989+(k==x?0:k==29?2:1);
  }
  for(int k=6;k<end74;k++){view[32*k+x]=987;view[32*k+29]=988;}
  for(int j=0;j<len;j++){
   if(j==pauseRow)line78(x+1,6+j,29);
   text(x+2,6+j,t==3?titles[j]:choices[t][j]);
   if(!t&&j==SAVE93&&active84)pair(14,6+j,"SLOT ",active84);
   if(t==1)text(x+18,6+j,on93(j)?"ON":"OFF");
   if(t==2&&running==4-j)text(x+14,6+j,"*");
   if(t==4){
    if(j==6)text(25,6+j,JOBS.disabled?"ON":"OFF");
    else if(HAZ[j])text(27,6+j,"*");
   }
  }
 }
 if(drop&&tab==5){
  const char *hint=pauseRow==6?"A:TOGGLE DISABLE":JOBS.disabled?(pauseRow==1?"DISABLE ON":"A:ENABLE DISASTERS"):HAZ[pauseRow]?"* ACTIVE":blocked91(pauseRow)?"TORNADO ACTIVE":pauseRow==1&&!E.fields?"NO FIELDS":"A:TRIGGER";
  if(pauseRow<6&&!JOBS.disabled&&!blocked91(pauseRow)&&(manualMarks102&(1u<<pauseRow)))hint="ENABLED  A:TRIGGER";
  text(0,18,hint);
 }else text(0,18,drop?UD ":SELECT":LR ":SELECT   " UP ":MENU");
 text(0,19,drop&&tab==5?"START:RESUME  B:BACK":drop?"START:RESUME  B:BACK A:OK":"START:RESUME  B:BACK A:OPEN");
}
static void fileSlots93(int op){
 if(op==SAVE93&&active84){alert=store84(active84-1)?1:foreign90?30:2;mode=MAP;return;}
 writing84=op!=LOAD93;confirm84=error84=editing90=0;
 if(!(writing84?scan84():preview91()))error84=4;
 else{for(int j=0;j<3;j++)readName90(j);if(writing84&&foreign90)error84=5;}
 // The DOS empty-load alert is separate from a failed scan or a foreign save.
 if(!writing84&&!error84&&!foreign90&&entries84[0].page<0&&entries84[1].page<0&&entries84[2].page<0)error84=6;
 pick84=active84?active84-1:0;
 // QUIT still shows the picker and the ordinary overwrite confirmation.
 // Only an explicit SAVE AS or an unsaved farm defaults to an empty slot.
 if(writing84&&(!saveQuit100||!active84)){
  for(int i=0;i<3;i++)if(entries84[i].page<0){pick84=i;break;}
 }else if(!writing84&&!active84){
  int last=newestSlot105();if(last>=0)pick84=last;
 }
 mode=LOAD;
}
static void openWindow93(int whichWindow){
 static const u8 windows[]={CATALOG,SILOS,REPORT,ATLAS,WEATHER,LEDGER,BANK,MAP,MARKET,EXPERT};
 cursor=row=0;
 layer72=mapHelp72=atlasFocus98=bankDigit72=0;mx72=tx;my72=ty;dirty72=1;resetFinance();
 windowRoot=mode=windows[whichWindow];project=0;
 if(mode==EXPERT){topic54=page54=0;reading54=1;}
 if(mode==MAP){editClosed102=0;ui=1;tool=drag=target=windowRoot=0;}
 marketPage=mode==MARKET;
}
static void pauseKey(int k,int d,int h){
 if(quitAsk90){
  if(k&2){quitAsk90=0;return;}
  if(h)quitChoice100=wrap(quitChoice100+h,3);
  if(k&1){
   quitAsk90=0;
   if(quitChoice100==0){saveQuit100=1;fileSlots93(SAVEAS93);}
   else if(quitChoice100==2)title90=1;
  }
  return;
 }
 if(resetAsk){
  if(k&2)resetAsk=0;
  else if(k&1){title90=2;resetAsk=0;}
  return;
 }
 if(k&8){mode=MAP;return;}
 if(k&2){if(drop)drop=0;else if(tab)tab=0;else mode=MAP;return;}
 if(k&768)return;
 if(!drop){
  if(d){tab=tab?0:1;return;}
  if(!tab)win=wrap(win+h,9);else tab=1+wrap(tab-1+h,5);
  if(!(k&1))return;
  if(tab){drop=1;pauseRow=tab==3?4-running:0;return;}
  sound=FX_CLICK;openWindow93(win);return;
 }
 pauseRow=wrap(pauseRow+d,lengths93[tab-1]);
 if(!(k&1))return;
 if(tab==3){running=4-pauseRow;elapsed=0;mode=MAP;return;}
 if(tab==4){
  // The DOS Windows menu and icon bar do not play the same samples.
  sound=pauseRow==6?FX_COMPBEEP:pauseRow==3||pauseRow==9?FX_CLICK:0;
  openWindow93(pauseRow);return;
 }
 if(tab==5){
  if(pauseRow==6)JOBS.disabled^=1;
  else{
   manualDanger91(pauseRow);
   if(alert==19+pauseRow){drop=tab=0;mode=MAP;}
  }
  return;
 }
 if(tab==1)switch(pauseRow){
 case ABOUT93:creditElapsed102=creditPage78=0;mode=ABOUT77;break;
 case NEW93:resetAsk=1;break;
 case SAVE93:case SAVEAS93:case LOAD93:fileSlots93(pauseRow);break;
 case CROP93:openCrop90();break;
 case QUIT93:quitChoice100=1;quitAsk90=1;break;
 }
 else if(pauseRow==0)song=song?0:9;
 else if(pauseRow==2)L.buy^=1;
 else if(pauseRow==7)L.lease^=1;
 else EXTRA.options^=optionBits93[pauseRow];
}
