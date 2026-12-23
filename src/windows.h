// A window owns BG tiles 0..539 until it closes. Leave the map and save data intact.
#include "frames74.h"
#include "briefing.h"
static int weekValue78[12];
static int meterDirty79,meters[5],maturity77,quality77;
static int sheet,skyArt,weatherDirty79;
static void picture(int x,int y,int id){
 portrait=id;
 for(int j=0;j<60;j++)view[32*(y+j/12)+x+j%12]=680+j;
}
// DOS 0x9AA0 picks one of three COWMAN files once when the dialog opens.
// Use the frame order at 0x96A7..0x9737, with a nine-tick hold (0x9B8A).
static int cowSeries103,cowStep103;
static void beginCow103(void){
 int k=advance89(&LOCAL.stream)&3;
 cowSeries103=k?k-1:0;cowStep103=houseClock=0;
}
static int cowFrame103(int delta){
 static const u8 frames[3][12]={{0,1,2,2,1,0,3,4,4,3,1,0},{0,1,1,2,3,3,0},{0,1,2,3,3,3,2,1,0,0}};
 static const u8 lengths[]={12,7,10};
 int update=!houseClock;
 houseClock+=delta*4389*50;
 while(houseClock>=9*262144){
  houseClock-=9*262144;update=1;
  if(++cowStep103==lengths[cowSeries103])cowStep103=0;
 }
 return update?5*cowSeries103+frames[cowSeries103][cowStep103]:-1;
}
static void slotKey84(int d,int a,int b){
 if(error84==6){if(a||b){error84=0;mode=PAUSE;}return;}
 if(b){
  if(confirm84)confirm84=0;
  else{if(active84)readName90(active84-1);mode=PAUSE;if(saveQuit100){saveQuit100=0;quitAsk90=quitChoice100=1;}}
  return;
 }
 if(error84>=4)return;
 if(d&&!confirm84){pick84=wrap(pick84+d,3);error84=0;}
 if(!a)return;
 if(!writing84&&entries84[pick84].page<0){error84=1;return;}
 if(!confirm84&&entries84[pick84].page>=0){confirm84=1;return;}
 confirm84=0;
 if(writing84){
  if(!store84(pick84)){error84=foreign90?5:2;return;}
  if(saveQuit100){saveQuit100=0;title90=1;}
  alert=1;
 }else{
  if(!recall84(pick84)){error84=3;pending91[pick84]=0;readName90(pick84);return;}
  manualMarks102=0;editClosed102=0;
  readName90(pick84);
  lossDismiss=held54=houseNotice=event72=running=elapsed=target=0;
  for(int i=0;i<8;i++)pending72[i]=due75[i]=0;
  homeField();if(HAZ[0]||HAZ[1]){center(EXT.x,EXT.y);seek(EXT.x,EXT.y);}
  alert=3;
 }
 mode=MAP;
}
static void loadDialog(void){
 panel(1,3,28,14);
 text(3,4,writing84?(pauseRow==SAVEAS93?"SAVE AS":"SAVE GAME"):"LOAD GAME");
 if(active84)pair(16,4,"CURRENT ",active84);
 for(int j=0;j<3;j++){
  int y=6+2*j;Entry84*e=&entries84[j];
  number(3,y,j+1);text(5,y,label90[j][0]?label90[j]:"UNTITLED");
  if(e->page<0)text(15,y,foreign90?"UNAVAILABLE":"EMPTY");
  else{dollars79(27,y,e->cash);if(!writing84&&pending91[j])text(13,y,"*");}
  if(j==pick84)ring78(18,8*y-2,204,12);
 }
 // Keep prompts clear of the slot list. Both shortcut lines sit directly
 // above the lower wood rail, also when accessed from the running farm.
 if(editing90){
  text(3,12,"NAME");text(9,12,draft90);ring78(71+8*cursor90,94,10,12);
  text(3,14,UD ":CHAR " LR ":MOVE L/R:SKIP");
  text(3,15,"SEL:CLEAR  B:BACK  A:SET");
 }else{
  if(error84||confirm84||(!writing84&&pending91[pick84]))
   text(3,12,error84==5?"OTHER CROP DATA ON FLASH":error84==4?"CANNOT SCAN":
        error84==1?(foreign90?"OTHER CROP DATA ON FLASH":"EMPTY SLOT"):error84==2?"SAVE FAILED":error84==3?"LOAD FAILED":
        confirm84?(writing84?"OVERWRITE THIS SLOT?":
                   bootLoad93?"LOAD THIS FARM?":"LOSE UNSAVED CHANGES?"):"* CHECK ON LOAD");
  if(error84>=2&&error84<=4&&redError)number(16,12,redError);
  if(error84>=4){
   text(3,14,writing84?"WRITES DISABLED":"LOAD UNAVAILABLE");text(3,15,"B:BACK");
  }else if(confirm84){
   text(3,14,"B:CANCEL");text(3,15,"A:CONFIRM");
  }else{
   text(3,14,writing84?UD ":SLOT    SELECT:NAME":UD ":SELECT SLOT");
   text(3,15,writing84?"B:BACK            A:SAVE":"B:BACK            A:LOAD");
  }
 }
 for(int y=3;y<=16;y++)for(int x=1;x<=28;x++){
  u16*t=view+y*32+x;
  if(y==3||y==16)*t=984+(y==3?0:5)+(x==1?0:x==28?2:1);
  else if(x==1||x==28)*t=x==1?987:988;
 }
}
static u16 scheduleCode107[12];
static void statusWindow(void){
 // The clock can advance while the seed picker is open. Keep the
 // highlighted date valid before showing it, not on the next L/R press.
 if(actions72==SEEDS101){
  if(week<earliest())week=earliest();
  if(pickerWeek101<NOW)pickerWeek101=NOW;
 }
 meterDirty79=1;sheet=19;card=G(CROP);head("SCHEDULE");
 int t=week%48,season=t>=45||t<=9?0:t<=22?1:t<=33?2:3;
 static const char*const seasons[]={"WINTER","SPRING","SUMMER","FALL"};
 static const char*const shortSeason[]={"WIN","SPR","SUM","FAL"};
 int cashStart=start79(29,F.cash)-1;
 int next=text(10,0,cashStart>=21?seasons[season]:shortSeason[season]);
 number(next+1,0,year[N]+L.years+week/48);
 const u16 *p=param[card];
 int lag=delayOf(&BED);
 Assessment a=assess(p[0],DATA[3]-lag,DATA[12],p[8],DEAL?DEAL:L.market[CROP]);
 int live=DATA[1]==4;

 int base=clip(week/4*4,228);
 for(int j=0;j<12;j++){
  int r=base+j,idx=(48*L.profile+r)%240;

  if(fieldTool72){
   int val=fieldTool72==1?rainRows93(CLIM)[idx]:tempRows93(CLIM)[idx];
   weekValue78[j]=clip(val,255);
  }
  scheduleCode107[j]=codeAt(r);
  if(r==week&&actions72!=TOOLS101)ring78(37+16*j,56,18,18);
 }

 text(2,11,"VALUE");dollars79(17,11,live?a.sale:0);
 text(2,12,"MATURE");
 maturity77=live?(int)(((u32)a.maturity*56+32767)>>16):0;

 text(19,11,"CROP");text(18,12,"QUALITY");
 quality77=live?(a.loss>>14):3;
 if(live)block72(26,11,2,2,767);
 int idx[]={10,8,9,6,15};
 int lo=(signed char)(p[5]-2*DATA[13]),hi=(signed char)(p[6]+2*DATA[14]);
 if(lo<0)lo=0;
 int mid=lo+(hi-lo)/2;
 unsigned water=DATA[6];
 int band=water<(unsigned)lo?0:water<(unsigned)mid?1:water<(unsigned)hi?2:4;

 for(int j=0;j<5;j++){
  int v=DATA[idx[j]];
  meters[j]=(j<3?0:j==3?5:10)+(j==3?band:clip(v/52,4));


 }
 text(0,19,week<NOW?LR ":WK L/R:MON B:CLOSE":LR ":WK L/R:MON B:CLOSE A:PLAN");
 if(actions72>=2){schedulePicker101();return;}
 if(armed111&&actions72!=TOOLS101){
  static const char*const jobs[]={"CUT","CONTRACT","FERTILIZER","PESTICIDE","HERBICIDE","FUNGICIDE"};
  clear(19,1);
  text(0,19,armed111>=FIRST_CROP110?cropName[G(armed111-FIRST_CROP110)]:jobs[armed111-4]);
  text(11,19,armed111>=FIRST_CROP110&&alert==5?"PLAN FULL    B:BACK":
   (armed111==4?week<=NOW:armed111>=FIRST_CROP110?week<earliest():0)?"FUTURE WK    B:BACK":
   armed111>=6&&armed111<=9&&week!=NOW?"TODAY ONLY   B:BACK":"L/R:MON B:BACK A:OK");
  return;
 }
 if(actions72==TOOLS101){
  // Order follows the original command IDs, not the direction keys.
  static const Ring78 focus[]={
   {192,9,40,13},{0,0,0,0},{34,12,18,22},{54,12,18,22},{192,23,40,13},
   {167,13,10,10},{177,13,10,10},{157,22,10,10},{167,22,10,10},{177,22,10,10},
   {157,13,10,10}};
  static const char*const names[]={"TODAY","","RAINFALL","TEMP","CUT","CONTRACT","FERTILIZER","PESTICIDE","HERBICIDE","FUNGICIDE","HARVEST"};
  if(cmd72>=FIRST_CROP110){
   int i=cmd72-FIRST_CROP110;
   ring78(78+9*(i&7),13+9*(i>>3),10,10);
   clear(19,1);text(0,19,cropName[G(i)]);text(13,19,armed111?"DOWN:CALENDAR":"B:BACK A:SELECT");
   return;
  }
  Ring78 item=focus[cmd72];ring78(item.x,item.y,item.w,item.h);
  clear(19,1);
  text(0,19,names[cmd72]);
  text(12,19,armed111?"DOWN:CALENDAR":cmd72<=3?"B:BACK A:OK":"B:BACK A:SELECT");
 }else{
  if(week==NOW&&(alert==17||alert==18)){
   clear(19,1);text(0,19,msg[alert]);text(16,19,"B:CLOSE A:PLAN");
  }
 }
}
// Three 16px rows keep the original A/B/C/X quality stamps intact.
// The shifted halves of the shop font center the text beside each stamp.
enum {SELL_STAMP95=740, SELL_TOP95=756, SELL_BOTTOM95=816, SELL_GLYPHS95=60};
static void saleRow95(int j,int n,const char*name,int grade,int value){
 int y=8+j*3,x=8+(n>=99);
 if(saleFocus97&&n==cursor)ring78(38,y*8-1,188,18);
 rightNumber79(x-1,y,n+1);text(x,y,name);
 block72(20,y,2,2,SELL_STAMP95+4*grade);
 if(value<0)text(22,y,"IN USE");else dollars79(value>=100000?29:28,y,value);
 for(int col=5;col<=28;col++){
  u16 *v=view+32*y+col;
  int glyph=*v-880;
  if(glyph>0&&glyph<SELL_GLYPHS95){*v=SELL_TOP95+glyph;v[32]=SELL_BOTTOM95+glyph;}
 }
}
static void sellWindow(void){
 sheet=BG74_SELL;head("SELL");
 int count=refreshSale97();
 if(!saleFocus97)ring78(10,sellHerd?57:assetList?34:11,25,22);
 if(!count){
  text(8,11,"NOTHING FOR SALE");text(0,19,UD ":TYPE B:CLOSE");return;
 }
 text(0,19,saleFocus97?
      UD ":ITEM @:TYPE B:CLOSE A:SELL":UD ":TYPE B:CLOSE A:LIST");
 int first=cursor>2?cursor-2:0;
 if(assetList){
  int id=listEntry(cursor);saleName101(label[assetType(id)]);
  picture(16,2,pics[assetType(id)]);
  for(int j=0;j<3;j++){
   int n=first+j,item=listEntry(n);if(!item)break;
   saleRow95(j,n,label[assetType(item)],assetGrade95(item),quoteAsset(item));
  }
 }else if(sellHerd){
  Animal*a=&AN(cursor);picture(16,2,pics[17+a->sp]);
  saleName101(label[17+a->sp]);
  for(int j=0;j<3&&first+j<H.size;j++){
   int n=first+j;
   saleRow95(j,n,label[17+AN(n).sp],livestockGrade95(n),livestockValue(n));
  }
 }else{
  int bin=saleBin93(cursor);
  saleName101(cropName[G(LOT54(bin)-1)]);
  picture(16,2,crops[G(LOT54(bin)-1)]);
  for(int j=0;j<3;j++){
   int n=first+j,i=saleBin93(n);if(i<0)break;
   saleRow95(j,n,cropName[G(LOT54(i)-1)],QUALITY54(i)>>14,lotPrice(i));
  }
 }
 int len=12+(cursor>=9)+(cursor>=99)+(count>=10)+(count>=100);
 int x=number(text((30-len)/2,17,"ITEM: "),17,cursor+1);
 pair(x,17," OF ",count);
}
static void forecastWindow(void){
 sheet=BG74_WEATHER;head("WEATHER");dateAt(2,2,NOW);int season=NOW>=45||NOW<=9?0:NOW<=22?1:NOW<=33?2:3;
 // DOS 0x1ddec..0x1de54 uses 47 + 10 after week 44 and keeps zero at 10.
 int until=NOW>=45?57-NOW:NOW<=10?10-NOW:NOW<23?23-NOW:NOW<34?34-NOW:45-NOW;
 block72(16,2,1,1,833+season);block72(27,2,1,1,833+((season+1)&3));
 text(number(18,2,until),2," WK TO");
 int avg=0;weatherDirty79=1;skyArt=skyDay(L.day);forecastStrip();
 // DOS 0x1dcfc..0x1dd08 tests this profile but sums the base profile.
 for(int i=0;i<48;i++)if(rainRows93(CLIM)[L.profile*48+i])avg+=rainRows93(CLIM)[i];

 block72(2,5,5,4,776);block72(23,5,5,4,796);
 block72(8,5,1,6,816);block72(21,5,1,6,822);
 block72(2,4,5,1,847);block72(2,9,5,2,837);


 pair(2,12,"RAIN ",clip(MORE.rainDays[0]>>2,60));pair(11,12,"AVG ",avg>>2);text(18,12,"5 DAY FCST");
 text(1,19,"B:BACK");
}
// Keep the underlying DOS window selected while news is displayed. Quotes
// awaiting explicit confirmation are frozen so their terms cannot change.
static int liveClock93(void){
 return mode==MAP||mode==ATLAS||mode==FIELD||mode==ABOUT77||mode==LOGO77||(mode==REPORT&&!auto75)||mode==WEATHER||
        (mode==BANK)||(mode==MARKET&&!fileCrop90&&!confirmCrop90)||
        mode==SILOS||mode==CATALOG||mode==LEDGER||mode==EXPERT;
}
static void drawScreen(void){
 nr78=0;sheet=0;portrait=skyArt=-1;if(mode==SILOS)pic72=-1;
 if(liveClock93()&&EXTRA.notice&&!jet.screen&&!contestBox){
  int id=EXTRA.notice;
  // SIMFARM.EXE 0x3035C resolves each EVENTS.DAT index to its illustration.
  static const u8 photos103[]={76,76,74,74,76,76,75,74,76,75,74,75};
  clear(0,20);sheet=BG74_ILLUS;
  picture(9,2,id>=31&&id<=42?photos103[id-31]:74);
  for(int j=0;j<10;j++){
   const char*line=events72[id][j];int x=1;
   while(*line=='@'){x++;line++;} // DOS left padding in tax receipt 35.
   if(*line)text(x,8+j+(id==35?(j>=4?2:j>=3):0),line);
  }
  text(1,19,"B:BACK A:OK");goto decorate;
 }
 if(liveClock93()&&!jet.screen&&!contestBox){
  if(!event72&&pending72[N]&&!blueprint&&!tool&&!engineering&&!delivery&&!JOBS.vote&&!JOBS.loanLost){
   int b=0;while(!(pending72[N]&(1u<<b)))b++;
   pending72[N]&=~(1u<<b);event72=b?47+b:20;
  }
  if(event72){
   static const u8 photos[]={57,56,65,59,63,58,62,47,62,57,58};
   clear(0,20);sheet=BG74_ILLUS;head("FARM NEWS");picture(9,2,event72==20?63:event72==29?75:event72<48?74:photos[event72-48]);
   for(int j=0;j<10;j++)text(1,8+j,events72[event72][j]);
   text(1,19,"B:BACK A:OK");goto decorate;
  }
  if(JOBS.vote){
   clear(0,20);sheet=BG74_VOTE;head("TOWN DEVELOPMENT");ring78(8+56*(JOBS.vote-1),16,48,48);
   for(int i=0;i<4;i++)block72(1+7*i,2,6,6,680+36*i);
   text(1,19,LR ":PICK B:RESET A:VOTE");goto decorate;
  }
 }
 if(mode==ABOUT77||mode==LOGO77){
  clear(0,20);head("ABOUT SIMFARM");sheet=mode==ABOUT77?BG74_ABOUT:BG74_LOGO;
  text(1,19,"B:CLOSE");goto decorate;
 }
 if(mode==REMODEL){
  // DOS 0x1F36A uses portrait 74. At 0x1F3A5, -1 selects COWMAN.
  // Text from SIMFARM.EXE 0x88C5A and 0x88CC4.
  clear(0,20);
  if(houseNotice>0){
   // 0x9980 also draws picture 75 to the left of the animated cowboy.
   sheet=BG74_HOUSE;picture(4,2,75);block72(21,4,8,11,740);
   text(1,8,DOS_HOME_UP_1);
   text(1,9,DOS_HOME_UP_2);
   text(1,10,DOS_HOME_UP_3);
   text(1,11,DOS_HOME_UP_4);
   text(1,12,DOS_HOME_UP_5);
  }else{
   sheet=BG74_ILLUS;picture(9,2,74);
   text(1,8,DOS_HOME_DOWN_1);
   text(1,9,DOS_HOME_DOWN_2);
   text(1,10,DOS_HOME_DOWN_3);
   text(1,11,DOS_HOME_DOWN_4);
  }
  text(1,19,"B:BACK A:OK");goto decorate;
 }
 if(mode==MAP&&armed&&structure101()){
  int id=hitField()>=0?47:46;
  clear(0,20);sheet=BG74_ILLUS;picture(9,2,74);
  for(int j=0;j<10;j++)text(1,8+j,events72[id][j]);
  text(4,19,"B:CANCEL     A:YES");goto decorate;
 }
 if(mode==EXAM72){sheet=BG74_ILLUS;examine72();goto decorate;}
 if(mode==EXPERT){sheet=!reading54||topic54?BG74_EXPERT102:BG74_INDEX;expertView();goto decorate;}
 if(mode==REPORT){clear(0,20);sheet=BG74_EVAL;review54();goto decorate;}

 if(contestBox){
  clear(0,20);sheet=BG74_CONTEST;contestView();
  picture(9,2,contestPhoto103());
  goto decorate;
 }
 if(mode==CATALOG){sheet=1;catalogView();return;}
 if((mode==LOAD&&error84==6)||(mode==FIELD&&actions72==FIXED102)){
  clear(0,20);sheet=BG74_ILLUS;picture(9,2,74);
  if(mode==FIELD){
   text(3,10,DOS_HARVEST_1);text(3,11,DOS_HARVEST_2);
  }else{
   text(3,10,DOS_EMPTY_1);text(3,11,DOS_EMPTY_2);
  }
  text(12,19,"A:OK");goto decorate;
 }
 if(mode==LOAD){if(bootLoad93)clear(0,20);else rawView();loadDialog();return;}
 if(mode==PAUSE&&(resetAsk||quitAsk90)){
  clear(0,20);pauseView();head("FILE");sheet=BG74_RESET;goto decorate;
 }
 if(!jet.screen&&(mode==MAP||mode==EDITBAR||mode==PAUSE||mode==CHOICE)){rawView();
 if(mode==EDITBAR){
  if(editPick<15){
   const u8 *edges=editEdges106;
   int r=editPick<12?editPick/2:editPick-6;
   ring78(editPick<12?16*(editPick%2):0,8+edges[r],editPick<12?16:32,edges[r+1]-edges[r]);
  }
  else if(inForecast())ring78(0,0,32,9);
 }
 return;}
 clear(0,20);
 if(jet.screen==1){sheet=21;airView();
 if(JOBS.hangar){
 if(jet.row<3)ring78(30,toolY80(jet.row)-1,28,28);else ring78(184,112+16*(jet.row-3),40,16);
 ring78(188,16+32*JOBS.chemical,32,32);
 }}
 else if(jet.screen==2){rawView();return;}
 else if(mode==ATLAS){
  static const char*const layers[]={"OVERHEAD","PROPERTY","WEEDS","SOIL TOXICITY","GROUNDWATER","SOIL NUTRIENTS","FIELD PROFIT","DISEASE","PESTS"};
  sheet=2+N;head(layers[layer72]);
  int q=parcelIndex(mx72,my72);
  // Select the map panel just as we select a type icon. Preserve the
  // original inverted EDIT rectangle, including on the OVERHEAD layer.
  if(!mapHelp72&&atlasFocus98)ring78(47,15,130,130);
  if(!mapHelp72&&!atlasFocus98&&layer72){
   int i=layer72-1;
   ring78(8+19*(i%2),13+19*(i/2),18,18);
  }
  text(23,11,"LAND");text(23,12,"VALUE");dollars79(29,13,quoteLand(q,occupiedParcels()));
  if(!atlasFocus98)text(0,19,UD LR ":TYPE SEL:? B:BACK A:MAP");
  else if(layer72==1){
   int own=owner(q);
   const char*act=own==1?"SELL":!own&&F.cash>=(u32)quoteLand(q,occupiedParcels())?"BUY":0;
   if(act)text(24,2,act);
   text(0,19,UD LR ":MOVE SEL:? B:TYPE");if(act)text(text(23,19,"A:"),19,act);
  }else text(0,19,UD LR ":MOVE SEL:? B:TYPE A:GOTO");
 }else if(mode==MARKET&&fileCrop90){sheet=BG74_SWAP;cropView90();}
 else if(mode==FIELD)statusWindow();
 else if(mode==WEATHER)forecastWindow();
 else if(mode==SILOS)sellWindow();
 else if(mode==BANK){sheet=BG74_TERMINAL;head("BANK");financeView();}
 else if(mode==LEDGER){
  sheet=BG74_BAL;head("BALANCE SHEET");text(1,19,"B:WINDOWS  A:CLOSE");
 }else{
  rawView();
  switch(mode){
   case MARKET:sheet=BG74_HISTORY;break;


   default:sheet=30;break;
  }
 }
decorate:

 // Original round close button, wood texture and right end cap.
 if(view[0]==880)view[0]=598;
 if(view[29]==880)view[29]=599;
 for(int x=0;x<30;x++){
  int c=view[x]-848;
  if(c>=32&&c<=90)view[x]=540+(c==32?0:c-33);
 }
 for(int y=1;y<19;y++)for(int x=0;x<30;x++){
  u16 *v=view+y*32+x;
  if(sheet==BG74_TERMINAL&&x>=4&&x<=25&&y>=3&&y<=10&&*v>=880&&*v<944){*v-=280;continue;}
  if(*v==880)*v=(y-1)*30+x;
  else if(*v>880&&*v<944)*v-=280;
 }
 if(mode==EXAM72){
  // Map the panel, title, shop font and optional picture into the first
  // EXAM_END96 tiles. The permanent footer font stays at 880 and above.
  const u8 *cells=examMap96[0];
  for(int y=0;y<19;y++)for(int x=0;x<30;x++){
   u16 *v=view+y*32+x;
   if(*v<540)*v=cells[*v];
   else if(*v<740)*v=EXAM_BASE96+*v-540;
   else if(*v<756)*v=EXAM_BASE96+124+*v-740;
  }
 }
}
// Snapshot occupancy once per construction preview. Revalidate on commit.
static void render(void){
 groundReady97=0;
 if(mode!=PAUSE)menuCached=0;
 cachedGround=mode==MAP&&(tool||blueprint||delivery||engineering);
 if(cachedGround){
  for(unsigned j=0;j<sizeof(blockers);j++)blockers[j]=0;
  for(int j=0;j<H.size;j++)mark(blockers,AN(j).x*96+AN(j).y);
  for(int j=0;j<96;j++){
   Supply*r=H.feeders+j;if(r->qty||r->x||r->ytype)mark(blockers,r->x*96+(r->ytype&127));
  }
  OUTDOOR102(j)if(!carGone102(j)&&!assigned(carRef102(j))){
   Vehicle*v=&CAR(j);int p=v->x*96+v->y;mark(blockers,p);
   if(twoCells(TYPE(j))){p+=(v->h&2)?96:1;if(p<9216)mark(blockers,p);}
  }
 }
 drawScreen();cachedGround=groundStep97=0;
}
