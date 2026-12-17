#ifndef HOSTCHECK
#include "titledata.h"
#include "flightdata.h"
#include "atlas.h"
#include "book79.h"
#include "townart.h"
static void dma(u32 dest,const void*src,u32 words){
 W(0xd4)=(u32)src;W(0xd8)=dest;W(0xdc)=0x80000000|words;
 __asm__ volatile("nop\nnop":::"memory");
}
#include "mixer103.h"
static void frame(void){while(R(6)>=160){}while(R(6)<160){}}
#include "intro93.h"
// Hide only the tiles actually behind text and toolbar objects.
static int covered105(int x,int y,int top){
 if(tool||blueprint||delivery||engineering){
  int upper=ty-Y>=(tool?17:blueprint?10:11);
  return upper?y<2:y>=18;
 }
 return ui&&(y<top||y>=top+17||(x<4&&tx-X>=4));
}
void game(void){
 R(0)=128;R(0x204)|=3;R(0x84)=128;R(8)=31*256+128;
 mixerInit103();init();setupScreen93(1);
restoreVideo90:
 R(0)=128;
 dma(0x5000000,palette,256);dma(0x6000000,graphics,944*32);
 dma(0x6010000,pointer[0],64);
 volatile u16 *oam=(volatile u16*)0x7000000;
 for(int j=0;j<128;j++)oam[j*4]=512;
 *(volatile u16*)0x5000202=0;*(volatile u16*)0x5000204=32767;
 dma(0x6010080,stockArt,1440);dma(0x6017800,stockArt[45],1024);
 for(unsigned i=0;i<sizeof(animalPalette)/2;i++)((volatile u16*)0x5000200)[i+3]=animalPalette[i];
 for(int i=0;i<96;i++)((volatile u16*)0x5000200)[113+i]=uiPalette[i];
 dma(0x6017500,weatherIcons,160);
 dma(0x6011000,controls,6784);dma(0x6014500,statusFont,6144);
 for(int i=0;i<16;i++)((volatile u16*)0x5000200)[209+i]=controlPal[i];
 for(int i=0;i<7;i++)((volatile u16*)0x5000200)[225+i]=weatherPal[i];

 // Three transparent 8x8 OBJ tiles immediately after the weather icons.
 *(volatile u16*)0x50003d0=1023;
 volatile u16*edge78=(volatile u16*)0x6017640;
 for(int i=0;i<32;i++){edge78[i]=i<4?232*257:0;edge78[32+i]=(i&3)?0:232;
  edge78[64+i]=i<2?232*257:i==2?232:0;}
 // OBJ 952..959: a 32x8 horizontal rule keeps the popup + HUD under 128 objects.
 for(int i=0;i<128;i++)edge78[96+i]=(i%32)<4?232*257:0;
 // The cartridge is read-only. Keep the cache on the game stack.
 int oldPage78=-1,weatherMode=-1;
 // TM2 / 256 = 65536 Hz. Multiply by four for the 4389-count refresh scale.
 R(0x10a)=0;R(0x108)=0;R(0x10a)=0x82;
 u16 stamp81=R(0x108);
 int delta81=1;
 int venue=-1;
 int lastPointer101=0;
 int panelLoaded99=0,vehicleLoaded=0,oldCount=0,custom=0,highlight=-1;
 int last=0,repeat=0,prev=-1;
 int noticeFrames105=0;
 watchAtlas105=atlasEdge105=0;
 for(;;){
  // Recover missed refreshes with the previous key state. Never replay edges.
  int flying81=jet.screen==2;
  int oldX81=X,oldY81=Y,moved81=0,storm81=HAZ[0]||HAZ[1]||HAZ[3];
  if(flying81)sound=0;
  for(int q=1;flying81&&q<delta81;q++){
   int held=pilotInput(last,last);
   if(held)airKey(held,0,0);
   if(jet.screen==2&&(jet.clock+=4389*25)>=262144){
    jet.clock-=262144;flyStep();moved81=1;
   }
   if(jet.screen!=2){render();if(sound){play();}break;}
  }
  watchStart103=watchAtlas105=0;
  int k=~R(304)&1023,t=k&~last;
  if(mode==ATLAS&&!mapHelp72&&atlasEdge105&&!(t&15))t=atlasEdge105;
  atlasEdge105=0;
  if(startEdge103&&mode==MAP&&!t&&!event72&&!EXTRA.notice&&!jet.screen&&!JOBS.vote&&!contestBox&&!houseNotice&&!due75[N]&&!JOBS.loanLost)t=8;
  startEdge103=0;
  if(flying81&&jet.screen!=2)t=0;
  else if(jet.screen==2)t=pilotInput(k,last);
  else if(k&240){
   // Keep the existing hold delay and repeat period on a slow MAP redraw.
   int step=mode==ATLAS&&atlasFocus98&&layer72!=1?delta81:1;
   if(t&240)repeat=16;
   else if((repeat-=step)<=0){repeat=4;if(!inForecast())t|=k&240;}
  }
  if(mode==MAP&&sheet==BG74_VOTE&&JOBS.vote){
   if(t&2)pressed75=0;
   else if(pressed75){
    t=k&1?0:1;if(t)pressed75=0;
   }else if(t&1){pressed75=1;t=0;}
  }else pressed75=0;
  t=examineKeys96(k,t);
  last=k;
  if(t){
   if((t&7)==1){
    int quitIO=mode==PAUSE&&quitAsk90&&quitChoice100==0;
    int menuIO=mode==PAUSE&&drop&&tab==1&&pauseRow>=SAVE93&&pauseRow<=LOAD93&&!resetAsk&&!quitAsk90;
    int slotIO=mode==LOAD&&!editing90&&error84<4&&(confirm84||(writing84&&entries84[pick84].page<0));
    if(menuIO||slotIO||quitIO){
     silence103();
     const char *s=(menuIO||quitIO)?(!quitIO&&pauseRow==SAVE93&&active84?"SAVING  DO NOT POWER OFF":"CHECKING SAVE SLOTS"):
                    writing84?"SAVING  DO NOT POWER OFF":"LOADING FARM DATA";
     frame();
     volatile u16 *line=(volatile u16*)0x600f800+19*32;
     for(int j=0;j<30;j++)line[j]=848+(*s?*s++:' ');
    }
   }

   action(t);
   if(title90){
    silence103();R(0)=128;
    int slides=title90==1;title90=0;setupScreen93(slides);goto restoreVideo90;
   }
   if(sound){play();}
  }
  if(mode==ATLAS&&!mapHelp72){atlasHeld105=k&3;watchAtlas105=1;}
  // Successful I/O temporarily borrows the forecast row. Errors and news
  // wait for acknowledgement, and a slow flash transaction costs no time here.
  if(mode!=MAP||(alert!=1&&alert!=3))noticeFrames105=0;
  else if(t||!noticeFrames105)noticeFrames105=120;
  else if((noticeFrames105-=delta81>8?1:delta81)<=0){
   noticeFrames105=alert=0;render();
  }
  if(jet.screen==2&&(jet.clock+=4389*25)>=262144){
   jet.clock-=262144;sound=0;flyStep();moved81=1;
   if(jet.screen!=2){render();if(sound){play();}}
  }
  if(moved81&&jet.screen==2){
   int oldX=oldX81,oldY=oldY81,storm=storm81;
   if(storm)render();
   else if(X!=oldX||Y!=oldY){
    airScroll=1;scrollX=X-oldX;scrollY=Y-oldY;render();airScroll=0;
   }
   else airView();
  }
  if(houseNotice&&!event72&&!EXTRA.notice&&mode==MAP&&!contestBox&&!jet.screen&&!engineering&&!blueprint&&!tool&&!delivery&&!JOBS.vote&&!JOBS.loanLost){
   mode=REMODEL;if(houseNotice>0)beginCow103();render();sound=houseNotice>0?FX_CHEERS:FX_BOOS;play();
  }
  int originalSong=song;if(song==9)song=moodSong();
  if(song&&EVENT_WEEKS)song=EVENT_KIND==4?SONG_RODEO:SONG_CARNIVAL;
  if(song&&mode==REMODEL&&houseNotice>0)song=5;bgm();song=originalSong;
  if(liveClock93()&&running&&!holdingMove105()&&!event72&&!JOBS.vote&&!EXTRA.notice){
   sound=0;
   if(mode==MAP&&(HAZ[0]||HAZ[1]||(HAZ[3]&&EXT.town[0]<139))){
    EXT.town[3]+=5;if(EXT.town[3]>=6){EXT.town[3]-=6;int p=EXT.phase;stormTicks(1);if(!EXT.phase||!p)render();}
   }
   // DOS advances on (ticks - last) > 640, 256, 128 or 64 at 50 Hz.
   // 4389 / 262144 s per GBA refresh. Keep the fractional remainder.
   static const u16 ticks93[]={0,641,257,129,65};
   int day93=ticks93[running]*262144;
   elapsed+=4389*50*delta81;
   if(elapsed>=day93){
    elapsed-=day93;
    int inSchedule102=mode==FIELD,previousYear102=L.years;
    watchStart103=mode==MAP&&!(last&8)&&!jet.screen;
    nextDay();
    if(inSchedule102&&mode==FIELD){
     if(I>=E.fields||hitField()!=I){mode=MAP;actions72=0;}
     else if(L.years!=previousYear102){
      week=clip(week-48,239);pickerWeek101=clip(pickerWeek101-48,239);
     }
    }
    // Atlas is a snapshot. Rebuild on opening, moving or changing layers.
    if(mode!=MAP&&(JOBS.vote||JOBS.loanLost||houseNotice||due75[N])){
     saleFocus97=assetList=sellHerd=bankDigit72=windowRoot=0;mode=MAP;
    }
    if(mode==SILOS)refreshSale97();
    render();
   }
   int due=(unsigned)elapsed*16u/(unsigned)day93;
   if(running&&due>H.pad){vehicleSteps((due-H.pad)*8);animalSteps(due-H.pad);H.pad=due;
    for(int i=0;i<E.fields;i++)if(JOB54(i).stage==3){if(mode==MAP&&ui&&!tool&&!blueprint&&!delivery&&!engineering){paintBeds();playHUD();}break;}
   }
   if(sound){play();}
  }
  aboutTime102(delta81);timers75();
  // Finish CPU work before VBlank. Only the transfer belongs there.
  if(mode==ATLAS&&sheet==2+(int)N&&
     (custom!=sheet||dirty72||meterDirty79||weatherDirty79||airDirty80))
   liveAtlas(custom==sheet);
  int marketUpdate98=sheet==BG74_HISTORY&&(custom!=sheet||marketDirty98);
  if(marketUpdate98)marketArt98();
  frame();
  u16 now81=R(0x108);
  int ticks81=4*(int)(u16)(now81-stamp81);
  stamp81=now81;delta81=1;
  while(ticks81>=6584){ticks81-=4389;delta81++;}


  int shade=sheet?0:HAZ[4]?2:skyDay(L.day)==3?(todayTemp()<=32?2:1):0;

  // Distinguish EXAMINE from other windows that use the same artwork.
  int panel96=mode==EXAM72?-1:sheet,leavingExam96=custom==-1;
  if(custom!=panel96||marketUpdate98||meterDirty79||weatherDirty79||airDirty80||(sheet==BG74_LOGO&&oldPage78!=creditPage78)||(mode==ATLAS&&dirty72)){dirty72=0;
   if(mode==EXAM72){
    dma(0x6000000,examArt96,EXAM_BASE96*32);
    dma(0x6000000+EXAM_BASE96*64,woodFont,60*32);
    dma(0x6000000+(EXAM_BASE96+60)*64,shopFont,64*32);
    // The 16 tiles before the portrait hold just the examined item's contents.
    int addr=0x6000000+(EXAM_BASE96+124)*64,i=inspectIndex101;
    if(inspectId72==94){
     dma(addr,sign72[96+4*livestockGrade95(i)],128);
    }else if(inspectId72==92){
     for(int j=0;j<D(i)[3];j++){
      int id=bin54(i,j)-1;
      const void*src=graphics+217*32;
      if(id>=25&&id<41)src=crp[G(id-25)][13];
      else if((unsigned)id<7||(id>=21&&id<=24))
       src=inside54[id>=21?id-14:id>=4&&!MATE(12*i+j)?11+id-4:id];
      dma(addr+j*64,src,32);
     }
    }else if(inspectId72==93){
     int w=lotSize(i);
     for(int j=0;j<w*w;j++){
      int s=i+j;
      const void*src=graphics+217*32;
      if(s<E.capacity&&!BROKEN54(s)&&SILO54(i)[0]==SILO54(s)[0]&&SILO54(i)[1]==SILO54(s)[1]&&LOT54(s))
       src=crp[G(LOT54(s)-1)][13];
      dma(addr+j*64,src,32);
     }
    }
   }else if(sheet){
    const void*bg=sheet>=70?(const void*)frames74[sheet-70]:sheet>=22?(const void*)panelArt72[sheet-22]:sheet==19?(const void*)field72:sheet==21?(const void*)airFrame:mode==ATLAS?(const void*)packedBank:sheet==1?(const void*)shopFrame:sheet>=19?(const void*)fieldFrames[sheet-19]:(const void*)frames[sheet-2];
    if(marketUpdate98){bg=packedBank;marketDirty98=0;}
    if(sheet==BG74_BAL)bg=book79();
    if(sheet==21)bg=airPanel80();
    airDirty80=0;
    if(meterDirty79&&mode==FIELD&&sheet==19){
     const u8*base79=bg;routesDirty=1;
     for(int i=0;i<34560;i++)packedBank[i]=base79[i];
     static const u8 cx79[]={33,74,115,166,208};
     for(int i=0;i<5;i++)for(int y=0;y<20;y++)for(int x=0;x<35;x++)
      dot79(cx79[i]-17+x,103+y,face79[meters[i]][y*35+x]);
     bg=packedBank;
    }
    meterDirty79=0;
    if(sheet==BG74_WEATHER)bg=weather79();
    weatherDirty79=0;
    if(sheet==1){
     routesDirty=1;
     for(int i=0;i<34560;i++)packedBank[i]=((const u8*)shopFrame)[i];
     panelText79(180,69,"PRICE");panelText79(172,93,"OWN");
     bg=packedBank;
    }
    if(sheet==BG74_LOGO){bg=credits78[creditPage78];oldPage78=creditPage78;}
    dma(0x6000000,bg,17280);
    dma(0x6000000+540*64,sheet==1?buyBars:woodFont,60*32);
    if(sheet==BG74_TERMINAL){
     volatile u16*p=(volatile u16*)0x6009600;
     const u8*f=(const u8*)shopFont;
     for(int i=0;i<4096;i+=2)*p++=(f[i]==f[0]?terminalColors74[0]:terminalColors74[1])|((f[i+1]==f[0]?terminalColors74[0]:terminalColors74[1])<<8);
    }else dma(0x6009600,shopFont,2048);
    if(sheet==BG74_SELL){
     // Portrait ends at tile 739. Tiles 880 and above are permanent.
     dma(0x6000000+SELL_STAMP95*64,sign72[96],16*32);
     volatile u16*top=(volatile u16*)(0x6000000+SELL_TOP95*64);
     volatile u16*bottom=(volatile u16*)(0x6000000+SELL_BOTTOM95*64);
     const u16*font=(const u16*)shopFont;
     for(int i=0;i<SELL_GLYPHS95*32;i++){
      top[i]=(i&16)?font[i-16]:font[0];
      bottom[i]=(i&16)?font[0]:font[i+16];
     }
    }
   }else if(!leavingExam96){dma(0x6000000,graphics,880*32);prev=-1;}
   custom=panel96;
  }
  if(sheet)weatherMode=-1;
  else if(weatherMode!=shade){
   weatherMode=shade;venue=-1;
   dma(0x6000000,shade==1?(const void*)rainpal54:shade==2?(const void*)frostpal54:(const void*)graphics,(leavingExam96?EXAM_END96:539)*32);
  }
  if(mode==REMODEL&&houseNotice>0){
   int frame=cowFrame103(delta81);
   if(frame>=0)dma(0x6000000+740*64,cow54[frame],88*32);
  }
  if(mode==EXPERT&&sheet==BG74_EXPERT102&&!reading54)for(int j=0;j<6;j++)dma(0x600aa00+j*1152,thumb72[homepics[j]],18*32);
  if(mode==EXPERT&&sheet==BG74_INDEX&&reading54&&!topic54)for(int j=0;j<8;j++)dma(0x600aa00+j*256,j?sign72[marks72[j]-539]:crp[G(0)][0],128);

  if(sheet==1){
   int item72=buyIndex();
   dma(0x6000000+800*64,woodFont,60*32);
   if(item72<25)dma(0x6000000+756*64,preview72[item72],384);
   else for(int i=0;i<12;i++){
    int x=i%4,y=i/4;
    const void*p=x>=1&&x<3&&y<2?(const void*)crp[G(buyChoice)][y*2+x-1]:(const void*)(graphics+(19+x)*32);
    dma(0x6000000+(756+i)*64,p,32);
   }
  }
  if(sheet==BG74_SWAP)for(int i=0;i<16;i++)dma(0x600aa00+i*256,crp[G(i)][0],128);
  if(sheet==1)dma(0x6000000+740*64,buyPressed[buyTab],16*32);
  if(mode==EXPERT&&sheet==BG74_EXPERT102&&reading54&&topic54){
   dma(0x6000000+740*64,thumb72[66],18*32);
   dma(0x600aa00,thumb72[portrait],18*32);
  }else if(sheet==1||portrait>=0)dma(mode==EXAM72?0x6000000+EXAM_PHOTO96*64:0x600aa00,pictures[sheet==1?art:portrait],1920);
  if(mode==FIELD&&sheet==19){
   for(int j=0;j<12;j++)if(view[8*32+1+2*j]==708+j){
    int phase=schedulePhase102[j];
    dma(0x6000000+(708+j)*64,crp[G(phase>>3)][4+(phase&7)],32);
   }
   dma(0x6000000+732*64,inside54[7],128);
   if((actions72==TOOLS101&&cmd72==5)||actions72==CONTRACT101){
    dma(0x6000000+736*64,sign72[655-539],128);
   }else if((actions72==TOOLS101&&cmd72==10)||actions72==HARVEST102){
    dma(0x6000000+736*64,sign72[659-539],128);
   }else if(actions72==TOOLS101&&cmd72>=6){
    static const u8 tools102[]={631-539,603-539,619-539,623-539};
    dma(0x6000000+736*64,sign72[tools102[cmd72-6]],128);
   }else dma(0x6000000+736*64,crp[G(pick)],128);
   volatile u16*selectedTick=(volatile u16*)(0x6000000+759*64);
   for(int k=0;k<32;k++){int a=tick72[0][k*2],b=tick72[0][k*2+1];selectedTick[k]=(a==13?2:a==2?1:a)+256*(b==13?2:b==2?1:b);}
   for(int j=0;j<16;j++)dma(0x6000000+64*(740+j),crp[G(j)][13],32);
   dma(0x6000000+756*64,graphics+440*32,32);dma(0x6000000+757*64,graphics+198*32,32);dma(0x6000000+758*64,graphics+209*32,32);
  }
  if(sheet==19){
   if(fieldTool72)for(int j=0;j<12;j++)dma(0x6000000+64*(780+2*j),digits78[weekValue78[j]],64);
   for(int m=0;m<2;m++){
    int x0=m?185:38;
    for(int y=6;y<26;y++)for(int x=x0;x<x0+16;x++)if(y==6||y==25||x==x0||x==x0+15){
     int off=((y/8)*30+x/8)*64+8*(y&7)+(x&7);
     volatile u16*p=(volatile u16*)(0x6000000+(off&~1));
     int shift=8*(off&1);
     *p=(*p&~(255<<shift))|((fieldTool72==m+1?ink77[3]:field72[0][off])<<shift);
    }
   }
   volatile u16*bar=(volatile u16*)(0x6000000+760*64);
   for(int x=0;x<56;x+=8)for(int y=0;y<8;y++)for(int k=x;k<x+8;k+=2)
    *bar++=ink77[k<maturity77?1:0]|(ink77[k+1<maturity77?1:0]<<8);
   dma(0x6000000+767*64,sign72[96+4*quality77],128);
  }

  if(sheet==BG74_EVAL){
   for(int i=0;i<8;i++)if(problems75&(1<<i))dma(0x600aa00+256*i,sign72[64+4*i],128);
   for(int i=0;i<count75;i++)dma(0x600aa00+256*(8+i),crp[choices75[i]][0],128);
   dma(0x6000000+744*64,graphics+(200+seasonIndex75)*32,32);
   dma(0x6000000+745*64,season75[seasonIndex75],128);
   // The 80x8 meter spans two tile rows. Write its interior directly
   // into EVAL's unique background tiles, preserving both bevels.
   for(int i=0;i<5;i++)for(int y=6;y<14;y++){
    int tile=(2*i+y/8)*30+14;
    volatile u16*row94=(volatile u16*)(0x6000000+tile*64+(y&7)*8);
    int c=1+warning75[i];
    for(int j=0;j<80;j+=2)
     row94[(j/8)*32+(j&7)/2]=bar75[j<levels75[i]?c:0]|(bar75[j+1<levels75[i]?c:0]<<8);
   }
  }
  if(sheet==BG74_VOTE)for(int i=0;i<4;i++)
   dma(0x600aa00+i*2304,town74[i+(JOBS.vote==i+1?(pressed75?8:4):0)],36*32);
  if(sheet==21){
   int v[]={JOBS.fuel,JOBS.tank,JOBS.damage};
   for(int i=0;i<3;i++){
    dma(0x600a600+i*1536,airFaces76[dial76(i,v[i])],768);

    dma(0x6000000+(796+i*20)*64,airButtons76[6+2*i+(JOBS.chemical==i)],640);
   }
   for(int i=0;i<2;i++)dma(0x6000000+(856+i*10)*64,airFly76[2*i+(jet.row==3+i)],320);
  }
  if(skyArt>=0){
   dma(0x6000000+837*64,degrees78[clip(todayTemp(),160)],320);
   int tf=todayTemp();dma(0x6000000+847*64,evap78[tf<64?0:tf<96?1:2],160);
   dma(0x6000000+776*64,dial74[clip(tf>>5,4)],640);
   static int vane77,wind77;
   static const u8 delay77[]={64,64,60,8,8,4,4,4,2,2,2,2};
   if(running&&(wind77+=50)>=60*(delay77[clip(L.wind>>3,11)]+1)){wind77=0;vane77^=1;}
   dma(0x6000000+796*64,vane74[vane77],640);
   dma(0x6000000+833*64,graphics+200*32,128);
   dma(0x6000000+816*64,temp74[clip(tf,105)],192);
   dma(0x6000000+822*64,rain74[clip(MORE.rainDays[0]>>2,60)],192);
   dma(0x6000000+828*64,graphics+204*32,160);
  }
  int show=EVENT_WEEKS?(EVENT_KIND==4?1:2):0;
  if(sheet)venue=-1;
  else if(venue!=show){
   if(show)dma(0x6000000+483*64,venueArt[(show-1)*35],35*32);
   else dma(0x6000000+483*64,graphics+483*32,35*32);
   venue=show;
  }
  if(prev!=(int)N&&!sheet){
   dma(0x6000000+64*635,terrainArt[N],48*32);
   dma(0x6000000+64*848,terrainArt[N][48],32*32);
   for(int i=0;i<16;i++){
    dma(0x6000000+64*(816+i),crp[G(i)][12],32);
    dma(0x6000000+64*(832+i),crp[G(i)][13],32);
    dma(0x6000000+64*(539+i*4),crp[G(i)],128);
    dma(0x6000000+64*(688+i*8),crp[G(i)][4],256);
   }
   prev=N;
  }
  if((mode==CHOICE&&!sheet)||(mode==LOAD&&!sheet)||inWeatherPopup()||(mode==PAUSE&&drop&&!sheet)||inForecast())dma(0x6000000+944*64,panelTiles,1536);
  else{dma(0x6000000+944*64,crp[card],384);}
  if(mode==CHOICE&&!sheet)popupArt101(inside54);
  if(!sheet&&mode==MAP&&!contestBox&&!jet.screen)venueCells();
  dma(0x600f800,view,640);
  int shape101=editCursor101();
  if(lastPointer101!=shape101){
   dma(0x6010000,pointer[shape101],64);
   lastPointer101=shape101;
  }
  if(jet.screen==2){
   dma(0x6017800,flightPic[jet.dir],128);
   oam[0]=0x2000|(((ty-Y)*8-4)&255);oam[1]=0x4000|(((tx-X)*8-4)&511);oam[2]=960;
  }else if(!sheet&&mode==MAP&&!jet.screen){
   int off=shape101?3:-1;
   if(tx-X==29&&off>0)off=0;
   oam[0]=((ty-Y)*8+off)&255;oam[1]=0x4000|(((tx-X)*8+off)&511);oam[2]=0;
  }else oam[0]=512;
  if(!sheet&&mode==MAP&&!jet.screen){
   int b=open54();if(b>=0)for(int j=0;j<D(b)[3];j++)dma(0x6000000+64*(944+j),inside54[slotArt54[j]],32);
   dma(0x6000000+64*956,inside54[14],64);
  }
  int used=0;
  if(mode==EXAM72&&inspectId72==94){
   Animal*a=&AN(inspectIndex101);
   int t=a->sp*8+a->h+(a->age>adultWeeks[a->sp]?478:0);
   int off=4*(++used);oam[off]=0x2000|76;oam[off+1]=24;oam[off+2]=4+2*t;
  }
  for(int j=0;j<nr78;j++){
   Ring78 q=rings78[j];
   for(int side=0;side<4;side++){
    int vertical=side>=2,n=vertical?q.h:q.w;
    int wide=!vertical&&n>=32,span=wide?32:8;
    for(int pos=0;pos<n&&used<127;pos+=span){
     int d=n==5?0:pos+span>n?n-span:pos;
     int x=q.x+(vertical?(side&1?q.w-1:0):d),y=q.y+(vertical?d:(side&1?q.h-1:0));
     int o=4*(++used);oam[o]=(wide?0x6000:0x2000)|y;oam[o+1]=(wide?0x4000:0)|x;oam[o+2]=wide?952:n==5?950:946+2*vertical;
    }
   }
  }
  int focusCount78=used;
  if(jet.screen==2){
   for(int i=0;i<=jet.spray;i++){
    int off=4*(++used),x=(tx-X)*8-4,y=(ty-Y)*8-4;
    if(i){x-=stepX[jet.dir]*10;y-=stepY[jet.dir]*10;}else y+=jet.alt/2;
    dma(0x6017900+i*256,flightPic[i?16+(jet.phase&1):8+jet.dir],128);
    oam[off]=0x2000|(y&255);oam[off+1]=0x4000|(x&511);oam[off+2]=968+i*8;
   }
  }
  int pick=((mode==EDITBAR||mode==CHOICE)&&editPick<15)?editPick:-1;
  if(pick!=highlight){if(pick<0)dma(0x6013400,controls[144],2176);else dma(0x6013400,pressed[pick],2176);highlight=pick;}
  if(mode!=EXAM72&&(mode==MAP)!=vehicleLoaded){
   vehicleLoaded=mode==MAP;
   if(vehicleLoaded){dma(0x6011000,stockArt[77],2048);dma(0x6012400,streetArt,24*32);}
   else dma(0x6011000,controls,144*32);
  }
  if(mode==EDITBAR&&toolHelp99){
   if(!panelLoaded99){toolPanel99();panelLoaded99=1;}
   for(int i=0;i<4;i++){
    int o=4*(++used);oam[o]=12+64*(i/2);oam[o+1]=0xc000|(32+64*(i%2));
    oam[o+2]=0xf000|(128+64*i);
   }
  }else panelLoaded99=0;
  if(inWeatherPopup()){
   // The popup and START icons are mutually exclusive. Reuse OBJ 128..255
   // so the date font at 808..935 stays intact while the popup is open.
   dma(0x6011000,forecastArt[outlookIcons[0]==4?3:outlookIcons[0]],2048);
   int o=4*(++used);oam[o]=0x2000|40;oam[o+1]=0xc000|48;oam[o+2]=128;
  }
  if(mode==PAUSE&&!sheet){
   dma(0x6011000,controls,144*32);
   for(int i=0;i<9;i++){
    int o=4*(++used);oam[o]=0x2000|12;oam[o+1]=0x8000|(8+i*25);oam[o+2]=128+i*32;
   }
   for(int i=0;i<30;i++){
    int g=view[i]-880;if((unsigned)g>=64)continue;
    int o=4*(++used);oam[o]=0x2000|1;oam[o+1]=i*8;
    oam[o+2]=552+2*g+(tab&&i>=tabsX[tab-1]&&(tab==5||i<tabsX[tab])?128:0);
   }
  }
  int top105=editTop105(),sky105=top105?0:17;
  if((!sheet&&mode==MAP&&!jet.screen&&ui&&!tool&&!blueprint&&!delivery&&!engineering)||mode==EDITBAR||(mode==CHOICE&&!sheet)){
   if(mode!=MAP||tx-X>=4)for(int i=0;i<5;i++){
    int o=4*(++used);oam[o]=0x2000|(8*top105+i*32)|(i==4?0x4000:0);
    oam[o+1]=i==4?0x4000:0x8000;oam[o+2]=416+32*i;
   }
   if(inForecast())for(int i=0;i<3;i++){
    int o=4*(++used);oam[o]=0x2000|(16+16*i);oam[o+1]=40;oam[o+2]=936+2*outlookIcons[i];
   }
   // 8px high, aligned with the 32px toolbar. Leave alerts and cursor visible.
   if(!alert&&!target)for(int i=0;i<3;i++){
    int o=4*(++used);oam[o]=0x2000|sky105*8;oam[o+1]=2+10*i;oam[o+2]=936+2*outlookIcons[i];
   }
   // The date and funds use the gray DOS status font. Shortcuts on
   // the next line use the permanent white-on-black background font directly.
   for(int j=0;j<2;j++){
    int y=j?(top105==3?1:18):sky105;
    for(int i=0;i<30&&used<127;i++){
     int g=view[y*32+i]-880;if((unsigned)g>=64)continue;
     int o=4*(++used);oam[o]=0x2000|y*8;oam[o+1]=i*8;
     oam[o+2]=552+2*g+(j?256:i>=4&&inForecast()?128:0);
    }
   }
  }
  // Hay is an object sprite, not a background tile like a trough.
  // Keep drawing the farm while focus is on the toolbar or field popup.
  int bar101=mode==EDITBAR||mode==CHOICE;
  if(!sheet&&jet.screen!=1&&(mode==MAP||bar101)){
   for(int i=0;i<H.siteN&&used<=123;i++)if(H.sites[i][0]==15){
    int x=H.sites[i][1]-X,y=H.sites[i][2]-Y;
    int phase=(L.day+H.pad/4)&3;
    for(int j=0;j<4;j++){
     int u=x+j%2,v=y+j/2;
     if((unsigned)u>=30||(unsigned)v>=20)continue;
     if((bar101?(v==0||v>=18||u<4):covered105(u,v,top105))||popupCovers101(u,v))continue;
     int off=4*(++used);oam[off]=0x2000+v*8;oam[off+1]=u*8;
     oam[off+2]=4+2*(35+(j>=2?j:phase?2+phase*2+j:j));
    }
   }
   int ox=X,oy=Y;
   for(int j=0;j<H.size+96&&used<127;j++){
    int x,y,t;
    if(j<H.size){
     Animal*a=&AN(j);x=a->x-ox;y=a->y-oy;t=a->sp*8+a->h+(a->age>adultWeeks[a->sp]?478:0);
     if((a->flags&4)&&(open54()<0||depotFor(a->x,a->y)!=open54()))continue;
    }else{
     Supply*s=H.feeders+j-H.size;if(!s->qty||s->ytype<128)continue;
     x=s->x-ox;y=(s->ytype&127)-oy;t=s->qty>409?32:s->qty>=308?33:34;
    }
    if((unsigned)x>=30||(unsigned)y>=20)continue;
    if(bar101&&(x<4||y==0||y>=18||popupCovers101(x,y)||
       (inForecast()&&x>=4&&y<=7)||(inWeatherPopup()&&x>=6&&x<14&&y>=5&&y<13)))continue;
    if(!bar101&&covered105(x,y,top105))continue;
    int off=4*(++used);oam[off]=0x2000+y*8;oam[off+1]=x*8;oam[off+2]=4+2*t;
   }
  }
  u32 rigRows[20]={0};
  if(!sheet&&mode==MAP&&jet.screen!=1)OUTDOOR102(i){
   if(used>=126)break;
   if(carGone102(i)||assigned(carRef102(i)))continue;
   const Vehicle*v=&CAR(i);int t=TYPE(i),h=v->h/2;
   static const u8 base[]={0,4,8,20,12,28,0,48};
   int pic=base[t]+h*(t==5||t==7?4:t==3||t==4?2:1);
   for(int j=0;j<=twoCells(t);j++){
    int x=v->x-X+j*(h&1),y=v->y-Y+j*!(h&1);
    if((unsigned)x>=30||(unsigned)y>=20)continue;
    if(covered105(x,y,top105))continue;
    if(!drawCell92(rigRows,x,y))continue;
    int o=4*(++used);oam[o]=0x2000+y*8;oam[o+1]=x*8;oam[o+2]=128+2*(pic+j);
   }
  }
  if(!sheet&&mode==MAP&&!jet.screen&&EXTRA.courier.ref&&used<126){
   Rig*q=&EXTRA.courier;int x=q->x-X,y=q->y-Y;
   if(drawCell92(rigRows,x,y)){int o=4*(++used);oam[o]=0x2000+y*8;oam[o+1]=x*8;oam[o+2]=128+2*(q->h/2);}
  }
  if(!sheet&&mode==MAP&&jet.screen!=1)for(int i=0;i<E.fields;i++){
   const Job*j=&JOB54(i);if(!j->kind)continue;
   for(int a=0;a<3;a++){
    const Rig*q=a==0?&j->lead:a==1?&j->tool:&j->truck;if(!q->ref)continue;
    int t=a==2?7:a==0?(j->kind==5?4:0):j->kind==5?5:j->kind==4?3:j->paid?2:1;
    int h=q->h/2;
    const u8 pics[]={0,4,8,20,12,28,0,48};
    int pic=pics[t]+h*(t==5||t==7?4:t==3||t==4?2:1);
    for(int k=0;k<=twoCells(t)&&used<126;k++){
     int x=q->x-X+k*(h&1),y=q->y-Y+k*!(h&1);
     if((unsigned)x>=30||(unsigned)y>=20||covered105(x,y,top105))continue;
     if(!drawCell92(rigRows,x,y))continue;
     int o=4*(++used);oam[o]=0x2000+y*8;oam[o+1]=x*8;oam[o+2]=128+2*(pic+k);
    }
   }
  }
  if(!sheet&&mode==MAP&&jet.screen!=1&&(HAZ[0]||HAZ[1])&&used<126){
   int x=((int)EXT.x-X)*8,y=((int)EXT.y-Y)*8;
   if(x>-32&&x<240&&y>-32&&y<160){
    dma(0x6012000,stormPic[(HAZ[1]?4:0)+((stormClock()/8)&3)],512);
    int o=4*(++used);oam[o]=0x2000|(y&255);oam[o+1]=0x8000|(x&511);oam[o+2]=256;
   }
  }
  if(!sheet&&mode==MAP&&!jet.screen&&!contestBox&&!tool&&!delivery&&!engineering&&!blueprint){
   for(int i=0;i<16&&used<127;i++){
    StreetCar*c=LOCAL.cars+i;int x=c->x-X,y=c->y-Y;
    if(!c->type||(unsigned)x>=30||(unsigned)y>=20||(unsigned)(view[32*y+x]-150)>=24)continue;
    if(carHidden(i))continue;
    int o=4*(++used);oam[o]=0x2000+y*8;oam[o+1]=x*8;oam[o+2]=288+8*(c->type-1)+c->dir;
   }
   if(EVENT_WEEKS&&EVENT_KIND==4)for(int p=0;p<144&&used<127;p++)if((townByte(p)&15)==4){
    int x=p/12*8+2+((LOCAL.frame>>4)&1)-X,y=p%12*8+3+((LOCAL.frame>>5)&1)-Y;
    if((unsigned)x>=30||(unsigned)y>=20||(unsigned)(view[y*32+x]-483)>=35)continue;
    int o=4*(++used);oam[o]=0x2000+y*8;oam[o+1]=x*8;oam[o+2]=320+2*((LOCAL.frame>>2)&7);
   }
  }
  if(contestBox||EXTRA.notice||(mode==MAP&&sheet)){if(used>oldCount)oldCount=used;used=focusCount78;oam[0]=512;}
  for(int j=used+1;j<=oldCount;j++)oam[j*4]=512;
  oldCount=used;
  R(0)=0x1140;
 }
}
#endif
